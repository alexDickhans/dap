# DAP Firmware — Buildroot external tree
======================================

Radxa CM3 (RK3566 / Cortex-A55) OS bring-up lives here. Hardware (KiCad) stays
under `hardware/`. Project notes live in the Agent Store, not this repo.

This tree is a **BR2_EXTERNAL** you point at an upstream Buildroot checkout.
v1 builds an aarch64 rootfs + SDK on a host PC **today**, without CM3 hardware
or Rockchip boot blobs. U-Boot / kernel / eMMC flash packaging are stubbed for
CM3 IO bring-up next.

Decisions locked for v1
-----------------------
| Topic | Choice |
|-------|--------|
| Init | BusyBox (not systemd) |
| SELinux | Off |
| Decode path | **FFmpeg** (not MPD / GStreamer) |
| BT audio | BlueZ + bluez-alsa |
| UI toolkit | Undecided — **no Qt / Chromium** |
| Notion track | “Create Buildroot Config” + “Create Tool Chain” = same bring-up |

Layout
------
```
firmware/
  README.md                          (this file)
  buildroot-external/
    external.desc                    # name: DAP → BR2_EXTERNAL_DAP_PATH
    Config.in / external.mk
    configs/
      dap_cm3_defconfig              # baseline lean image
      dap_cm3_dev.config             # fragment: dropbear + i2c-tools + usbutils
    board/dap/cm3/
      readme.txt                     # board notes + flashing stubs
      post-image.sh                  # image packaging stub
      rootfs-overlay/                # etc/, ALSA, version, USB gadget sketch
```

Host dependencies
-----------------
Debian/Ubuntu-ish packages (adapt for your distro):

```bash
sudo apt update
sudo apt install -y \
  build-essential git make gcc g++ \
  which sed awk binutils diffutils findutils \
  gzip bzip2 perl tar cpio unzip rsync file bc \
  wget curl python3 \
  libncurses-dev
```

Optional for later QEMU smoke / image tooling: `qemu-system-aarch64`,
`device-tree-compiler`, `mtools`.

Pin Buildroot
-------------
Use the **2025.02** LTS line (tested against `2025.02.18`):

```bash
# sibling of the dap repo is fine
git clone https://github.com/buildroot/buildroot.git
cd buildroot
git checkout 2025.02.18
```

Configure & build
-----------------
From the Buildroot tree, with `DAP_REPO` pointing at this git checkout:

```bash
export DAP_REPO=/path/to/dap
export BR2_EXTERNAL="${DAP_REPO}/firmware/buildroot-external"

make dap_cm3_defconfig
make -j"$(nproc)"
```

Outputs (typical):
- `output/images/rootfs.tar.gz` — root filesystem
- `output/images/rootfs.ext2` / `.ext4` — ext4 image for later eMMC slotting
- `output/host/` — host tools + cross toolchain (also packaged by `make sdk`)

Dev image (SSH)
---------------
Baseline defconfig stays lean (no Dropbear). For bring-up networking:

```bash
make dap_cm3_defconfig
support/kconfig/merge_config.sh -m .config \
  "${BR2_EXTERNAL}/configs/dap_cm3_dev.config"
make olddefconfig
make -j"$(nproc)"
```

Toolchain SDK (non-Buildroot apps)
----------------------------------
Same bring-up track as the defconfig — one Buildroot build produces both
rootfs and the relocatable SDK:

```bash
make sdk
# → output/images/<tuple>_sdk-buildroot.tar.gz
```

On your machine / CI:

```bash
mkdir -p ~/dap-sdk && tar -C ~/dap-sdk -xzf output/images/*_sdk-buildroot.tar.gz
# follow the SDK's relocate / environment script, then e.g.:
#   aarch64-buildroot-linux-gnu-gcc -o hello hello.c
```

CMake projects can use the toolchain file inside the SDK. Keep app code
outside Buildroot until you package it; link against the SDK sysroot so ABI
matches the rootfs.

Pre-CM3 testing
---------------
1. **Required today:** `make dap_cm3_defconfig` + `make` completes; confirm
   `output/images/rootfs.tar.gz` and `make sdk` tarball exist.
2. **Optional QEMU:** aarch64 virt smoke is *not* wired in this defconfig (no
   kernel/bootloader). If you want a smoke path later, either add a separate
   `dap_qemu_virt_defconfig` based on Buildroot’s `qemu_aarch64_virt_defconfig`
   with the same package set, or boot the rootfs under a mainline virt kernel.
   Do **not** block CM3 rootfs work on QEMU.

What builds vs what is stubbed
------------------------------
| Builds on host now | Stubbed until CM3 IO / blobs |
|--------------------|------------------------------|
| Toolchain (glibc, aarch64 / A55) | U-Boot `radxa-cm3-io-rk3566` |
| BusyBox rootfs + packages above | ATF / Rockchip BL31 |
| ext4 + tar rootfs images | Kernel + `rk3566-radxa-cm3-io` DTS |
| SDK tarball | ES9038Q2M driver / DT |
| Overlay ALSA + USB gadget script | genimage flash layout / rkdevtool steps |
| | Wi-Fi/BT firmware for final SKU |

See `buildroot-external/board/dap/cm3/readme.txt` for board-level notes.

Quick reference
---------------
```bash
BR2_EXTERNAL=/path/to/dap/firmware/buildroot-external make dap_cm3_defconfig
make -j$(nproc)
make sdk
```

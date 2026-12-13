# DAP Firmware - Buildroot External Tree

Radxa CM3 (RK3566 / Cortex-A55) OS bring up starts and lives here.


Dependincies
-----------------

Debian:

```bash
sudo apt update
sudo apt install -y \
    build-essential git make gcc g++ gpg \
    sed awk binutils diffutils findutils \
    gzip bzip2 perl tar cpio unzip rsync file bc \
    wget curl python3 \
    libncurses-dev
```

Downloading Buildroot
-------------
Use the **2025.02** LTS Line

Wget:

```bash
wget https://buildroot.org/downloads/buildroot-2025.02.tar.xz
tar -xf buildroot-2025.02.tar.xz
rm buildroot-2025.02.tar.xz
cd buildroot-2025.02
```

Git:

```bash
git clone https://gitlab.com/buildroot.org/buildroot.git
cd buildroot
git checkout 2025.02.x
```

Configure & Build
-----------------

```bash
export DAP_REPO=/path/to/dap_repo
export BR2_EXTERNAL="${DAP_REPO}/firmware/buildroot-external"

make dap_cm3_defconfig
make -j"$(nproc)"
```

Outputs (typical):
- `output/images/rootfs.tar.gz` — root filesystem
- `output/images/rootfs.ext2` / `.ext4` — ext4 image slotted into `emmc.img`
- `output/images/emmc.img` — GPT image for the CM3 eMMC: U-Boot at 32 KiB, rootfs (`PARTLABEL=rootfs`) at 16 MiB. Flash over USB. The microSD is the music library, not this image.
- `output/images/u-boot-rockchip.bin`, `bl31.elf`, `rk3566_ddr_1056MHz_v1.18.bin`
- `output/images/Image` — Linux. The defconfig currently selects mainline 6.12.28. That choice is not locked; see `configs/kernel-radxa-rkr4.1.config`.
- `output/images/rockchip/rk3566-radxa-cm3-io.dtb` — stock RC119 CM3-IO, the default extlinux label
- `output/images/rockchip/rk3566-dap.dtb` — DAP carrier. Not the default boot. The `dap` label enables the ES9038Q2M card (`dap-es9038q2m`). `dap-play` sends ffmpeg to that card. Probe writes register 1 and register 14 bit 7. dap-ui writes volume registers 15 and 16. `dap-ui` is the 640x480 player and reads `/run/dap-input.sock`.
- `output/host/` — host tools + cross toolchain (also packaged by `make sdk`)

Dev Image (SSH)
--------------

```bash
make dap_cm3_defconfig
support/kconfig/merge_config.sh -m .config \
    "${BR2_EXTERNAL}/configs/dap_cm3_dev.config"
make olddefconfig
make -j"${nproc}"
```

Toolchain SDK (non-Buildroot Apps)
----------------------------------

```bash
make sdk
# → output/images/<tuple>_sdk-buildroot.tar.gz
```

On your machine / CI:

```bash
mkdir -p ~/dap.sdk && tar -C ~/dap.sdk -xzf output/images/*_sdk-buildroot.tar.gz
# follow the SDK's relocate / env script, then e.g.:
#   aarch64-buildroot-linux-gnu-gcc -o hello hello.c
```

CMake projects can use the toolchain file inside the SDK. Keep app code outside the Buildroot until you package it;
link against the SDK sysroot so ABI matches the rootfs.


See `buildroot-external/board/dap/cm3/readme.md` for board-level notes.

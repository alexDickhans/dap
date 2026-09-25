# DAP Firmware -- Buildroot External Tree
========================================

Radxa CM3 (RK3566 / Cortex-A55) OS bring up starts and lives here.


Host Dependincies
-----------------

Debian:

```bash
sudo apt update
sudo apt install -y \
    build-essential git make gcc g++ gpg \
    which sed awk binutils diffutils findutils \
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

make dap_cm3 defconfig
make -j"$(nproc)"
```

Outputs (typical):
- `output/images/rootfs.tar.gz` — root filesystem
- `output/images/rootfs.ext2` / `.ext4` — ext4 image for later eMMC slotting
- `output/host/` — host tools + cross toolchain (also packaged by `make sdk`)

Dev Image (SSH)
--------------

```bash
make dap_cm3_defconfig
support/kconfig/merge_conflict.sh -m .config \
    "${BR2_EXTERNAL}/configs/dap_cm3_dev.config"
make oldefconfig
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
mkdir -p ~/dap.sdk && tar -C ~/dap-sdk -xzf output/images/*_sdk-buildroot.tar.gz
# follow the SDK's relocate / env script, then e.g.:
#   aarch64-buildroot-linux-gnu-gcc -o hello hello.c
```

CMake projects can use the toolchain file inside the SDK. Keep app cod eoutside the Buildroot until you package it;
link against the SDK sysroot so ABI matches the rootfs.


See `buildroot-external/board/dap/cm3/readme.txt` for board-level notes.

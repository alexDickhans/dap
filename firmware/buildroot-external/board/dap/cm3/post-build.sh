#!/bin/sh
# Install /boot/extlinux/extlinux.conf.
# Buildroot runs this with TARGET_DIR and BR2_CONFIG set.

set -eu

BOARD_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)

# Read two symbols only. Do not source BR2_CONFIG: later lines use
# make functions such as $(TOPDIR), which are not shell.
cfg_val() {
	sed -n "s/^${1}=//p" "${BR2_CONFIG}" | head -n 1 | tr -d '"'
}

dts_name=$(cfg_val BR2_LINUX_KERNEL_INTREE_DTS_NAME)
keep_dirname=$(cfg_val BR2_LINUX_KERNEL_DTB_KEEP_DIRNAME)

if [ "${keep_dirname}" = "y" ]; then
	io_fdt="${dts_name}.dtb"
else
	io_fdt="$(basename "${dts_name}").dtb"
fi

if [ ! -f "${TARGET_DIR}/boot/${io_fdt}" ]; then
	echo "dap post-build: missing ${TARGET_DIR}/boot/${io_fdt}" >&2
	exit 1
fi

dap_fdt="rockchip/rk3566-dap.dtb"
if [ ! -f "${TARGET_DIR}/boot/${dap_fdt}" ]; then
	echo "dap post-build: missing ${TARGET_DIR}/boot/${dap_fdt}" >&2
	exit 1
fi

mkdir -p "${TARGET_DIR}/boot/extlinux"
sed -e "s|@IO_FDT@|/boot/${io_fdt}|" \
	"${BOARD_DIR}/extlinux.conf.in" \
	> "${TARGET_DIR}/boot/extlinux/extlinux.conf"
chmod 0644 "${TARGET_DIR}/boot/extlinux/extlinux.conf"

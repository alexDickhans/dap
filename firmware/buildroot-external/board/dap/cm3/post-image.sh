#!/bin/sh
# post-image.sh — DAP CM3 eMMC image.
#
# Buildroot runs this with the Buildroot tree as cwd (Makefile
# target-post-image) and exports BINARIES_DIR, BUILD_DIR, HOST_DIR.
# support/scripts/genimage.sh is that tree's script. It reads
# u-boot-rockchip.bin and rootfs.ext4 from BINARIES_DIR and writes
# emmc.img there. That file is the OS image for the module eMMC.
# The microSD is not a target of this script.
#
# Kernel and DTB are not inputs. See extlinux.conf.in.

set -e

BOARD_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)

support/scripts/genimage.sh -c "${BOARD_DIR}/genimage.cfg"

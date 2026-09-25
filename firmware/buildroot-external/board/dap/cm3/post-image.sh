#!/bin/sh
# post-image.sh — DAP CM3
#
# Full eMMC/SD image assembly (genimage + U-Boot/ITB) is deferred until the
# Rockchip boot chain and kernel/DTS are brought up on CM3 IO hardware.
# Today this script only summarizes what Buildroot already produced.

set -e

IMAGES="${BINARIES_DIR:-}"
echo "DAP CM3 post-image: bootloader/kernel packaging stubbed."
echo "Available images in ${IMAGES}:"
ls -la "${IMAGES}" 2>/dev/null || true
echo "Next: wire U-Boot (radxa-cm3-io-rk3566) + ATF + kernel DTS, then genimage."

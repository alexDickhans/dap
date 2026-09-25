#!/bin/sh
# dap-usb-gadget.sh — sketch for USB mass-storage gadget via configfs + libusbgx ideas.
# Requires kernel USB gadget + configfs support (enabled when CM3 kernel lands).
# Not started automatically; call manually during bring-up.

set -e

GADGET_NAME="${GADGET_NAME:-dap}"
UDC="${UDC:-}" # e.g. fc000000.usb — fill from /sys/class/udc once on hardware
STORAGE_FILE="${STORAGE_FILE:-/data/usb-share.img}"

CFG="/sys/kernel/config/usb_gadget/${GADGET_NAME}"

if [ ! -d /sys/kernel/config/usb_gadget ]; then
	echo "configfs USB gadget not available (kernel stub)." >&2
	exit 1
fi

if [ -z "${UDC}" ]; then
	UDC=$(ls /sys/class/udc 2>/dev/null | head -n1 || true)
fi

if [ -z "${UDC}" ]; then
	echo "No UDC found; plug USB-C device mode and retry." >&2
	exit 1
fi

mkdir -p "${CFG}"
cd "${CFG}"

echo 0x1d6b > idVendor  2>/dev/null || true  # Linux Foundation placeholder
echo 0x0104 > idProduct 2>/dev/null || true
mkdir -p strings/0x409
echo "DAP" > strings/0x409/manufacturer
echo "DAP USB Share" > strings/0x409/product
echo "0001" > strings/0x409/serialnumber

mkdir -p configs/c.1/strings/0x409
echo "Config 1" > configs/c.1/strings/0x409/configuration

mkdir -p functions/mass_storage.0
echo "${STORAGE_FILE}" > functions/mass_storage.0/lun.0/file
ln -s functions/mass_storage.0 configs/c.1/ 2>/dev/null || true

echo "${UDC}" > UDC
echo "gadget ${GADGET_NAME} bound to ${UDC}"

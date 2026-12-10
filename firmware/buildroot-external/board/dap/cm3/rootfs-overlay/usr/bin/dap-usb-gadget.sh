#!/bin/sh
# Export the microSD (sdmmc0, fe2b0000) as a USB mass-storage disk.
# The eMMC (fe310000, U-Boot mmc 0) is the rootfs and is never the LUN.
# No card: empty LUN, still bound. idVendor is the Linux Foundation placeholder.
# A bound gadget is what lets the UDC go configured.

set -e

GADGET_NAME="${GADGET_NAME:-dap}"
MARK=fe2b0000
EMMC=fe310000
CFG="/sys/kernel/config/usb_gadget/${GADGET_NAME}"
LOCK=/run/dap-usb-gadget.lock

lock()
{
	mkdir -p /run
	n=0
	while ! mkdir "${LOCK}" 2>/dev/null; do
		n=$((n + 1))
		if [ "$n" -gt 5 ]; then
			echo "dap-usb-gadget: busy" >&2
			exit 0
		fi
		sleep 1
	done
	trap 'rmdir "${LOCK}" 2>/dev/null || true' EXIT INT TERM
}

# Whole sdmmc0 disk, or nothing. Not a partition, not the eMMC.
find_disk()
{
	for devdir in /sys/class/block/mmcblk*; do
		[ -e "$devdir" ] || continue
		name=${devdir##*/}
		case "$name" in
		*p*)
			continue
			;;
		esac
		target=$(readlink -f "$devdir/device" 2>/dev/null || true)
		case "$target" in
		*"${EMMC}"*)
			continue
			;;
		*"${MARK}"*)
			;;
		*)
			continue
			;;
		esac
		if [ -b "/dev/${name}" ]; then
			echo "/dev/${name}"
			return 0
		fi
	done
	return 1
}

root_on_disk()
{
	base=$1
	src=$(awk '$2 == "/" { print $1; exit }' /proc/mounts)
	[ -n "$src" ] || return 1
	real=$(readlink -f "$src" 2>/dev/null || printf '%s' "$src")
	name=${real##*/}
	name=$(printf '%s' "$name" | sed 's/p[0-9][0-9]*$//')
	[ "$name" = "$base" ]
}

disk_base()
{
	printf '%s' "$1" | sed 's/p[0-9][0-9]*$//'
}

unmount_disk()
{
	base=$1
	list=""
	while read -r src mnt _; do
		if [ "$mnt" = "/" ]; then
			continue
		fi
		real=$(readlink -f "$src" 2>/dev/null || printf '%s' "$src")
		name=${real##*/}
		name=$(disk_base "$name")
		if [ "$name" = "$base" ]; then
			list="${list} ${mnt}"
		fi
	done < /proc/mounts
	for mnt in $list; do
		if ! umount "$mnt"; then
			return 1
		fi
	done
	return 0
}

prep()
{
	if ! awk '$3 == "configfs" { found = 1 } END { exit !found }' /proc/mounts; then
		mkdir -p /sys/kernel/config
		mount -t configfs none /sys/kernel/config
	fi
	modprobe libcomposite 2>/dev/null || true
	modprobe usb_f_mass_storage 2>/dev/null || true
	if [ ! -d /sys/kernel/config/usb_gadget ]; then
		echo "configfs USB gadget not available (kernel stub)." >&2
		return 1
	fi
}

udc_bound()
{
	if [ ! -r "${CFG}/UDC" ]; then
		return 1
	fi
	got=$(tr -d '\n' < "${CFG}/UDC")
	[ -n "$got" ]
}

read_lun()
{
	if [ ! -r "${CFG}/functions/mass_storage.0/lun.0/file" ]; then
		return 0
	fi
	tr -d '\n' < "${CFG}/functions/mass_storage.0/lun.0/file"
}

# Last gate before the write. Empty is allowed. Anything else must
# be the sdmmc0 disk and must not be the root disk.
assert_lun()
{
	disk=$1
	if [ -z "$disk" ]; then
		return 0
	fi
	base=${disk##*/}
	case "$base" in
	mmcblk*p*|mmcblk*boot*|mmcblk*rpmb*)
		echo "dap-usb-gadget: refusing ${disk}" >&2
		return 1
		;;
	esac
	if [ ! -b "$disk" ]; then
		echo "dap-usb-gadget: ${disk} is not a disk" >&2
		return 1
	fi
	target=$(readlink -f "/sys/class/block/${base}/device" 2>/dev/null || true)
	case "$target" in
	*"${EMMC}"*)
		echo "dap-usb-gadget: ${disk} is eMMC; not the LUN" >&2
		return 1
		;;
	*"${MARK}"*)
		;;
	*)
		echo "dap-usb-gadget: ${disk} is not sdmmc0; not the LUN" >&2
		return 1
		;;
	esac
	if root_on_disk "$base"; then
		echo "dap-usb-gadget: ${disk} is the root disk; not the LUN" >&2
		return 1
	fi
	return 0
}

give_back()
{
	if [ -x /usr/sbin/dap-music ]; then
		/usr/sbin/dap-music add || true
	fi
}

unbind()
{
	if [ ! -d "${CFG}" ]; then
		return 0
	fi
	if [ -f "${CFG}/functions/mass_storage.0/lun.0/file" ]; then
		echo > "${CFG}/functions/mass_storage.0/lun.0/file" 2>/dev/null || true
	fi
	if [ -f "${CFG}/UDC" ]; then
		echo > "${CFG}/UDC" 2>/dev/null || true
	fi
	rm -f "${CFG}/configs/c.1/mass_storage.0"
	rmdir "${CFG}/functions/mass_storage.0" 2>/dev/null || true
	rmdir "${CFG}/configs/c.1/strings/0x409" 2>/dev/null || true
	rmdir "${CFG}/configs/c.1" 2>/dev/null || true
	rmdir "${CFG}/strings/0x409" 2>/dev/null || true
	rmdir "${CFG}" 2>/dev/null || true
}

bind_lun()
{
	disk=$1
	if ! assert_lun "$disk"; then
		if [ -n "$disk" ]; then
			give_back
		fi
		return 1
	fi
	if [ -z "${UDC:-}" ]; then
		UDC=$(ls /sys/class/udc 2>/dev/null | head -n1 || true)
	fi
	if [ -z "${UDC}" ]; then
		echo "No UDC found; plug USB-C device mode and retry." >&2
		return 1
	fi

	mkdir -p "${CFG}"
	cd "${CFG}" || return 1

	echo 0x1d6b > idVendor  2>/dev/null || true  # Linux Foundation placeholder
	echo 0x0104 > idProduct 2>/dev/null || true
	mkdir -p strings/0x409
	echo "DAP" > strings/0x409/manufacturer
	echo "DAP Music" > strings/0x409/product
	echo "0001" > strings/0x409/serialnumber

	mkdir -p configs/c.1/strings/0x409
	echo 500 > configs/c.1/MaxPower  # mA, USB 2.0
	echo "Config 1" > configs/c.1/strings/0x409/configuration

	mkdir -p functions/mass_storage.0
	echo 1 > functions/mass_storage.0/lun.0/removable
	echo 0 > functions/mass_storage.0/lun.0/ro
	# Whole sdmmc0 disk. Never a file on the rootfs, never fe310000.
	if [ -n "$disk" ]; then
		if ! echo "$disk" > functions/mass_storage.0/lun.0/file; then
			cd / || true
			echo "dap-usb-gadget: ${disk} rejected" >&2
			give_back
			return 1
		fi
	else
		echo > functions/mass_storage.0/lun.0/file
	fi
	got=$(tr -d '\n' < functions/mass_storage.0/lun.0/file)
	if [ "$got" != "$disk" ]; then
		echo > functions/mass_storage.0/lun.0/file || true
		cd / || true
		echo "dap-usb-gadget: LUN is ${got:-empty}; not binding" >&2
		if [ -n "$disk" ]; then
			give_back
		fi
		return 1
	fi
	if ! ln -s functions/mass_storage.0 configs/c.1/; then
		cd / || true
		echo "dap-usb-gadget: function not linked" >&2
		if [ -n "$disk" ]; then
			give_back
		fi
		return 1
	fi
	if ! echo "${UDC}" > UDC; then
		cd / || true
		echo "dap-usb-gadget: UDC ${UDC} rejected" >&2
		if [ -n "$disk" ]; then
			give_back
		fi
		return 1
	fi
	cd / || true
	if [ -n "$disk" ]; then
		echo "gadget ${GADGET_NAME} bound to ${UDC} (${disk})"
	else
		echo "gadget ${GADGET_NAME} bound to ${UDC} (no card)"
	fi
}

do_start()
{
	cd / || true
	prep || return 1
	if [ -z "${UDC:-}" ]; then
		UDC=$(ls /sys/class/udc 2>/dev/null | head -n1 || true)
	fi
	if [ -z "${UDC}" ]; then
		echo "No UDC found; plug USB-C device mode and retry." >&2
		return 1
	fi
	disk=""
	if found=$(find_disk); then
		if root_on_disk "${found##*/}"; then
			echo "dap-usb-gadget: ${found} is the root disk; LUN left empty" >&2
		else
			disk=$found
		fi
	fi
	if [ -n "$disk" ]; then
		if ! unmount_disk "${disk##*/}"; then
			echo "dap-usb-gadget: ${disk} is mounted; LUN left empty" >&2
			disk=""
		fi
	fi
	if udc_bound; then
		got=$(read_lun)
		if [ "$got" = "$disk" ]; then
			return 0
		fi
	fi
	unbind
	bind_lun "$disk"
}

do_stop()
{
	cd / || true
	unbind
	give_back
}

do_remove()
{
	cd / || true
	if [ ! -r "${CFG}/functions/mass_storage.0/lun.0/file" ]; then
		return 0
	fi
	echo > "${CFG}/functions/mass_storage.0/lun.0/file" 2>/dev/null || true
	got=$(read_lun)
	if [ -n "$got" ]; then
		echo "dap-usb-gadget: LUN still ${got}; unbinding" >&2
		unbind
		prep || return 1
		bind_lun ""
	fi
}

lock
case "$1" in
start | add | "")
	do_start
	;;
stop)
	do_stop
	;;
remove)
	do_remove
	;;
*)
	echo "Usage: $0 {start|stop|add|remove}" >&2
	exit 1
	;;
esac

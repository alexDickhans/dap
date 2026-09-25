DAP — Radxa CM3 board directory (stubs)
=======================================

Target: Radxa CM3 (RK3566 Quad Cortex-A55), prefer 2 GB / 16 GB eMMC + Wi-Fi/BT.
OS on eMMC; user media libraries on MicroSD.

What this tree builds today
---------------------------
- aarch64 / Cortex-A55 Buildroot toolchain + rootfs (BusyBox init)
- Packages: ALSA, FFmpeg (decode path), BlueZ + bluez-alsa, FS tools, libusbgx
- `make sdk` for out-of-tree app development against the same toolchain

What is intentionally stubbed until CM3 IO / custom carrier
-----------------------------------------------------------
- U-Boot (community tip: radxa-cm3-io-rk3566) + Rockchip ATF/BL31 blobs
- Kernel + DTS (start from rk3566-radxa-cm3-io; custom dap DTS later)
- ES9038Q2M ASoC driver / DT bindings
- Wireless firmware blobs (match purchased CM3 Wi-Fi/BT SKU)
- genimage / full eMMC flash layout

Kernel strategy (open)
----------------------
Prefer a pragmatic bring-up: vendor Radxa kernel for Wi-Fi/BT/eMMC speed, or
mainline + board DTS for cleaner long-term. Decide when CM3 IO hardware is on
the bench; do not block rootfs/toolchain work on that choice.

Flashing (later)
----------------
Once U-Boot + kernel + genimage are wired:
1. Build: `make` produces images under `output/images/`.
2. Flash eMMC via USB gadget / rkdevtool / dd to SD for first boot — exact
   steps depend on the boot chain chosen above; document here when verified
   on CM3 IO.
3. Do not reformat user MicroSD media cards; mount for libraries only.

Overlay notes
-------------
rootfs-overlay/ provides:
  /etc/dap/version          image identity stub
  /etc/asound.conf          ALSA placeholder (card name TBD → ES9038Q2M)
  /usr/bin/dap-usb-gadget.sh  configfs gadget helper sketch (needs kernel)

DAP - Radxa CM3 Board Directory
================================

Target: Radxa CM3 (RK3566 4x Cortex-A55)

What this tree builds today
---------------------------
- aarch64 Buildroot toolchain + rootfs (BusyBox init)
- Packages: ALSA, FFmpeg, BlueZ + bluez-alsa, FS tools, libusbgx
- 'make sdk' for out-of-tree app development against the same toolchai

Boot chain
----------
- U-Boot v2025.01 defconfig `radxa-cm3-io-rk3566` (file
  `radxa-cm3-io-rk3566_defconfig` in that tag)
- TF-A v2.12 built from source, `PLAT=rk3568`, installed as `bl31.elf`
- rkbin DDR blob only: `bin/rk35/rk3566_ddr_1056MHz_v1.18.bin`
  (Buildroot 2025.02.18 pins rkbin commit b4558da0; that commit's
  `RKBOOT/RK3566MINIALL.ini` names this file as FlashData)
- `genimage.cfg` writes `emmc.img`: `u-boot-rockchip.bin` at 32 KiB,
  ext4 rootfs (`PARTLABEL=rootfs`) at 16 MiB. That image is flashed
  to the module eMMC over USB. The microSD is the music card.

Kernel and device tree
----------------------
BusyBox init. Not systemd.

The kernel choice is still open. `dap_cm3_defconfig` currently selects
mainline 6.12.28 so the tree builds. That is a recommendation, not a
decision. `configs/kernel-mainline-6.12.config` and
`configs/kernel-radxa-rkr4.1.config` are the two blocks. Do not merge
them together.

Default extlinux label `cm3-io` boots in-tree
`rockchip/rk3566-radxa-cm3-io.dtb` (stock RC119-CM3-IO, SKU
M116-D2E16W2). Label `dap` boots `rockchip/rk3566-dap.dtb`, the custom
carrier. The carrier dts is not applied on the IO board.

Fuel gauge U2 is the MAX17055 on i2c4, reg 0x36. R8 is 10 mOhm.
Read `/sys/class/power_supply/max170xx_battery/capacity`.

Still stubbed
-------------
- ES9038Q2M register writes. The module binds, turns clk_en on, releases
  RESETB, reads register 64, clears register 1 auto_select, and sets
  register 14 bit 7. clk_gear and master_mode stay at the power-on
  value (TBD). Volume is registers 15 and 16 (0x00 is 0 dB, 0.5 dB
  steps). hw_params checks 48/96 kHz stereo only.
- Native 44.1 kHz. i2s1_8ch MCLK comes from the CRU. CLK_I2S1_8CH_TX_SRC
  stays at 1188000000, which does not divide evenly by 44100. That needs
  CLK_I2S1_8CH_TX_FRAC or another parent. dap-play resamples to 48 kHz.
- Panel init sequence. VOP2, dsi0, the DPHY, and the panel node are
  on. 6.12 has no this compatible. Bytes are TBD. SCL/SDA are
  no-connect (9-bit SPI test mode, not I2C).
- PWM backlight period. pwm11 is on. No pwm-backlight node. The
  schematic and the BOM do not give a period. TPS61160 has no I2C.
- Wireless firmware blobs (match the purchased CM3 Wi-Fi/BT SKU)
- BQ25601 address is 0x6b. IINDPM stays at USB500 until the
  UDC is configured, then 2 A (1C of a 2 Ah cell).
- I2C addresses for the ATtiny1616

Playback
--------
`/usr/bin/dap-play FILE` runs ffmpeg into the `dap-es9038q2m` ALSA card
at 48 kHz. `/etc/asound.conf` names that card and puts softvol in front
of it. Softvol stays at 0 dB. Volume is ES9038 registers 15 and 16,
written by dap-ui.
Play drives hp_en high, clocks fault_clr once, and releases ~{mute}
(wire high, GAQW212GS closed). Stop asserts ~{mute} (wire low), drops
sel_iem and sel_mid, then drops hp_en. That edge sets U11 Q (D is
+3V3). Q is AND pin A. Power-up does not set it. sel_iem is the
100 ohm shunt, -20.8 dB. sel_mid is the 499 ohm shunt, -9.6 dB.
Both open is 0 dB on that divider.
Mute 1 holds the photorelay open during play.
Native 44.1 kHz is not used: it needs a CRU MCLK source.

Input
-----
`/usr/bin/dap-input` is the dev click-wheel stand-in. The default
backend `usb-kbd` reads a USB keyboard via evdev and writes one event
line per key to `/run/dap-input.sock`:

- up / down: `scroll +1` / `scroll -1` (repeats count)
- enter: `select`
- esc: `menu`
- space: `play`
- left / right: `prev` / `next`

`dap-input -b input-board` is the swap point for the ATtiny1616 driver.
That backend exits and says the address and IRQ are TBD. S31dap-input
starts the USB backend.

Player
------
`/usr/bin/dap-ui` is the 640x480 player. It reads the same event lines
from `/run/dap-input.sock` and draws files, search, and now-playing.
On the device it presents through a DRM/KMS dumb buffer (libdrm, no X).
S40dap-ui starts it. The panel node is on, and 6.12 still has no
this compatible, so a missing DRM card is logged and the process
keeps reading events.

`make host` in `package/dap-ui` builds a desktop binary that writes
PNG frames with `--dump-shots`. That binary is not installed on the
target. With no card mounted at `/media/music`, the screen uses a
built-in demo library. When `dap-music` has mounted an exFAT card
there, the list is that tree (flac, mp3, wav, ogg, aac, m4a). Pulling
the card returns the demo list. Volume on the now-playing screen is a
step from 0 to 100. The line under the bar is that step over 100, and
centered, the dB (step 100 is 0 dB, step 0 is -51 dB). That step is
`amixer -c dap-es9038q2m sset Volume` with code
(102 * (100 - step) + 50) / 100. Softvol stays at 0 dB. The peak bars read `/run/dap-peak`
(left and right, 0-100). No file, both are empty. `make host` steps
the heights. Selecting a file runs `dap-play` on that path. Pause
stops that process. Next and prev replace it.
Album art is an embedded picture in the file (ffmpeg, one frame),
or else cover.jpg, folder.jpg, cover.png beside it. No picture, no
box. The demo album is Why I Like the Robins (Hum). Its cover is
`demo-cover.jpg` in this package, installed at
`/usr/share/dap-ui/demo-cover.jpg`. Files is the folder list. Search
is a fixed query. Menu at the top of Files opens Search. `make host`
writes both screens.
Title, artist, album, and the length come from the file when ffprobe
can see them. No title tag, and the line stays the filename without
the extension.
The corner percent is
`/sys/class/power_supply/max170xx_battery/capacity`. No file, no
readout.

Kernel strategy (open)
----------------------
Recommend mainline 6.12.28: it is the RK3566 version Buildroot 2025.02.x
already builds, and `rk3566-radxa-cm3-io.dts` has been in mainline since
6.3. Radxa `linux-6.1-stan-rkr4.1` is the fallback if the bench shows
44.1 kHz or the FL7703 init will not fit mainline. Do not use rkr5.1
(CM3 board dts removed) or the 5.10 BSP profile. The DAP dts includes
mainline soc dtsi and does not build against the vendor tree as written.

Flashing
--------
1. Build: `make` produces `output/images/emmc.img`.
2. First flash is Maskrom on the RC119, with the microSD removed.
   Build the loader with rkbin `tools/boot_merger` on
   `RKBOOT/RK3566MINIALL.ini` (this tree's rkbin commit names the
   output in that ini), then `rkdeveloptool db <loader>`,
   `wl 0 emmc.img`, `rd`. `ef` erases the eMMC first when a bad image
   has to go. The RC119 OTG receptacle is the Micro-USB port, and the
   button held at power-on is SPI Disable (Radxa CM3 maskrom page).
3. Later reflashes: U-Boot `ums 0 mmc 0` (mmc 0 is the eMMC alias)
   exports the eMMC as a USB disk. `rockusb 0 mmc 0` is the same port
   for rkdeveloptool without Maskrom. Confirm `mmc list` before you
   export. Do not ums the microSD.
4. The microSD is the music library. Format it exFAT on the host and
   do not name the partition `rootfs`. The board mounts it read-only
   at `/media/music`.

USB disk
--------
S46dap-usb runs `/usr/bin/dap-usb-gadget.sh` and binds the OTG
port. The LUN is the sdmmc0 disk (sysfs `fe2b0000`), the whole
card, not a partition. The eMMC (`fe310000`, U-Boot mmc 0, the
rootfs) is never the LUN, and neither is a file on that rootfs.
No card: the gadget still binds, with an empty LUN. While the
LUN holds the card, `/media/music` is unmounted. `S46dap-usb stop`
gives the card back to dap-music and releases the port.
idVendor 0x1d6b is the Linux Foundation placeholder.

Overlay notes
-------------
rootfs-overlay/ provides:
  /etc/dap/version          image identity stub
  /etc/asound.conf          ALSA placeholder (card name TBD → ES9038Q2M)
  /usr/bin/dap-usb-gadget.sh  USB disk: sdmmc0 (fe2b0000) only
  /etc/init.d/S46dap-usb      start it; no card, empty LUN
  /etc/udev/rules.d/99-dap-usb-gadget.rules
  /usr/sbin/dap-music        mount sdmmc0 exFAT at /media/music, read-only
  /etc/udev/rules.d/99-dap-music.rules
  /etc/init.d/S45dap-music   coldplug fallback for that mount

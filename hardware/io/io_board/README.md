# io_board: Pocket DAP I/O board parts (KiCad 9)

Project-local KiCad library for I/O board parts. Starts with the **iPod 5th gen (Video) click wheel** flex interface (symbol + Hirose FH26 connector footprint + STEP).
File formats: symbols `20241209` (KiCad 9), footprints `20241229` (KiCad 9). They load in KiCad 9; `kicad-cli … upgrade` also accepts them.

```
io_board/
  io_board.kicad_sym     symbols (Footprint = io_board:<fp>)
  io_board.pretty/       footprints (3D = ${KIPRJMOD}/io_board/io_board.3dshapes/<file>)
  io_board.3dshapes/     STEP models
  datasheets/            PDFs (Datasheet fields point here via ${KIPRJMOD})
  previews/              symbols/, footprints/, 3d/ PNGs
  sym-lib-table, fp-lib-table  project-table snippets
```

## How to import
1. Copy the whole `io_board/` folder into the project root, so you have `<project>/io_board/io_board.kicad_sym`.
2. Copy `sym-lib-table` and `fp-lib-table` next to the `.kicad_pro`. If the project already has tables, paste the `(lib ...)` line into them instead. Then reopen the project.
   You can also add the libraries in *Preferences → Manage Symbol/Footprint Libraries → Project Specific*: nickname `io_board`, paths `${KIPRJMOD}/io_board/io_board.kicad_sym` and `${KIPRJMOD}/io_board/io_board.pretty`.
3. The nickname must be exactly `io_board`.

## Parts

| Group | Part (MPN) | LCSC | Symbol(s) | Footprints (**primary**) | 3D |
|---|---|---|---|---|---|
| UI | iPod 5th gen (Video) click wheel flex (13-pos 0.3 mm FPC) on Hirose FH26W-13S-0.3SHW(60) | C424653 | `iPod5G_ClickWheel` (ref J; pin = FPC contact = connector pad) | **`Hirose_FH26-13S-0.3SHW_2Rows-13Pins-1MP_P0.60mm_Horizontal`** | yes (KiCad packages3D STEP) |

## Wheel flex interface (sources)
- 13-position, 0.3 mm pitch FPC; iPod mainboard uses DDK FF12-13A-R11AL-3H; pin 1 = caret by "J1" on flex: https://theelectronvault.substack.com/p/ipod-video-5th-generation-click-wheel
- Same 13 pos 0.3 mm in Gigahawk's 5G breakout (TE 1-2328724-3, bottom contact): https://github.com/Gigahawk/clickwheel_breakout_5th_gen

## Pinout (UNVERIFIED, hobbyist reverse engineering)
| Pin | Name | Electron Vault (EV) | Gigahawk breakout net (wheel side J1) |
|---|---|---|---|
| 1 | GND | not stated | GND |
| 2 | BTN_MID | button input, active-low, internal pull-up | PB_MID_CW |
| 3 | BTN_LEFT | button input | PB_LEFT_CW |
| 4 | BTN_UP | button input | PB_UP_CW |
| 5 | BTN_RIGHT | button input | PB_RIGHT_CW |
| 6 | BTN_DOWN | button input | PB_DOWN_CW |
| 7 | UNKNOWN | unknown; 18k pull-up on iPod board | P3_1_CW (PSoC port) |
| 8 | SDI | data into wheel / loopback?; 18k pull-up | P1_7_CW |
| 9 | RESET | out, 500 ms high pulse after Menu+Select 5 s | P1_5_CW |
| 10 | WAKE | out, 20 ms high pulse on Menu/Select press | P1_3_CW |
| 11 | SDO | open-drain data out, 18k pull-up | P1_1_CW |
| 12 | CLK | open-drain clock ~53 kHz from wheel, 18k pull-up | P1_0_CW |
| 13 | VDD | supply into on-flex 3.0 V LDO (iPod rail up to ~4.75 V) | VCC |

Notes / assumptions
- Pin 1 = GND comes only from Gigahawk's net naming (EV lists 2–13). Button switches live on the iPod mainboard in 5G; the wheel PSoC (CY8C21434) digitises them. UP/DOWN/LEFT/RIGHT/MID names are Gigahawk's; on an iPod: up=Menu, down=Play/Pause, left=Prev, right=Next, mid=Select (mapping not verified).
- Protocol (EV): 4-byte LSB-first frames, byte0 0x1A, byte1 buttons, byte2 position 0–95, byte3 finger/EOF. Read as SPI slave with CS ignored.
- Conflict: an acidmods forum post (https://acidmods.com/forum/index.php?topic=33988.0) lists a 12-line pinout from PSoC pin tracing (pin 1 XRES, 12 Vdd, "I2C"). It disagrees with EV/Gigahawk on count and order and was not used.
- Gigahawk's 4th-gen research (https://github.com/Gigahawk/clickwheel_reverse_eng) is a different 8-pin wheel; protocol likely similar.

## Connector
Hirose FH26W-13S-0.3SHW(60), LCSC C424653 (JLC extended), 13 pos, 0.3 mm pitch, staggered 0.6 mm lead rows, ZIF front flip-lock, BOTTOM contact, FPC 0.2±0.03 mm.
Land: KiCad stock footprint generated from Hirose FH26 catalog (D49355); cross-checked against catalog p.4 "Recommended PCB mounting pattern": pads 0.3×0.8 / 0.3×0.65, B=3.0, C=3.6 for 13 pos. 15 pads (13 + 2 MP). FH26 vs FH26W = halogen-free variant, same dimensions.
Not substituted for the original DDK FF12-13A-R11AL-3H (no DDK datasheet found) or TE 1-2328724-3 (TE drawing download blocked; LCSC C3170061, also bottom contact).

## Unverified mechanical risks
- Flex tail thickness, width and contact length of the Apple flex (821-0372) are NOT sourced. FH26 needs 0.2±0.03 mm; Gigahawk reports the 5G cable is "a little too thin to be securely mounted". A stiffener may be needed.
- Contact side: iPod flex contact face vs. a bottom-contact connector depends on how you route the flex; confirm by inspecting the flex before layout (top-contact 0.3 mm 13P would mirror pin order).

## Symbol rules
- `exclude_from_sim yes` (no SPICE model).
- Power (VDD) on top, ground (GND) on bottom; buttons on the left; digital lines on the right.
- Pin number = FPC contact = connector pad number.

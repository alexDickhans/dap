# soc_footprints: Pocket DAP SoC, screen, USB path and power path (KiCad 8)

One project-local KiCad library with the parts for the four groups: **19 symbols, 24 footprints, 21 STEP models**, plus datasheets and previews.
Every part comes from an existing verified build (`master_lib/AlexParts`, and `analog_path_footprints` for the LP5907). No pinout or land pattern was invented.
The new parts are the AOS AO8814 dual MOSFET, the SHOU HAN TF-CARD H1.8 microSD socket, the TI TPS61160 backlight boost driver (which replaced the TPS60230 on 2026-10-17), the TI TPS61088 10 A boost converter (added 2026-10-22) and the Newhaven NHD-3.5-640480EF-MSXP screen on a Hirose FH12A-40S top-contact connector (see below). The NHD-3.5-640480EF-MSXP replaced the BuyDisplay ER-TFT028A5-4 on 2026-10-15 (which had itself replaced the Crystalfontz CFAF240320D0-020FN earlier that day); the ER-TFT028A5-4 symbol and datasheet were removed, and the FH12A-40S footprint was kept because the new screen uses the same 40-pin 0.5 mm top-contact connector. The AOS AO8814 replaced the FS8205A (both the TECH PUBLIC SOT-23-6 and Fortune TSSOP-8 builds) on 2026-10-15; their symbols, footprints, STEPs and datasheets were removed.
File formats: symbols `20231120` (KiCad 8), footprints `20240108` (KiCad 8). They load in KiCad 8 and 9.

```
soc_footprints/
  soc_footprints.kicad_sym     all symbols (Footprint = soc_footprints:<fp>)
  soc_footprints.pretty/       all footprints (3D = ${KIPRJMOD}/soc_footprints/soc_footprints.3dshapes/<file>)
  soc_footprints.3dshapes/     STEP models
  datasheets/                  PDFs (Datasheet fields point here via ${KIPRJMOD})
  previews/                    symbols/, footprints/, 3d/ PNGs
  sym-lib-table, fp-lib-table  project-table snippets
```

## How to import
1. Copy the whole `soc_footprints/` folder into the project root, so you have `<project>/soc_footprints/soc_footprints.kicad_sym`.
2. Copy `sym-lib-table` and `fp-lib-table` next to the `.kicad_pro`. If the project already has tables, paste the `(lib ...)` line into them instead. Then reopen the project.
   You can also add the libraries in *Preferences → Manage Symbol/Footprint Libraries → Project Specific*: nickname `soc_footprints`, paths `${KIPRJMOD}/soc_footprints/soc_footprints.kicad_sym` and `${KIPRJMOD}/soc_footprints/soc_footprints.pretty`.
3. The nickname must be exactly `soc_footprints`.

## Symbol rules used
* **One symbol per unique pinout.** The Footprint field is the LCSC/orderable package. Other packages with the same pin numbering are listed in `ki_fp_filters`, so they show up in the footprint chooser. Packages with different pin numbering get their own symbol.
* About **200 mil (5.08 mm) between adjacent pins** on a side, with 7.62 mm between functional groups. Power is on top and ground on the bottom. Bodies are sized so pin names can't collide. The Radxa CM3 is the exception: it keeps its original 100 mil layout, with 10 units (1 Power, 2 Control, 3 IO, 4 SD, 5 Ethernet, 6 USB, 7 PCIe, 8 Camera, 9 Display, 10 NC).
* Duplicate power/ground pins are stacked: one visible pin, and the extras are hidden and typed `passive`. NC pins are typed `no_connect`.
* Every symbol is `exclude_from_sim yes`, because none of these parts has a verified ngspice model. TI's LP5907 and TPS6xxxx models are encrypted, and the others have none.

## Parts

| Group | Part (MPN) | LCSC | Symbol(s) | Footprints (**primary**) | 3D |
|---|---|---|---|---|---|
| SoC | Radxa CM3 (RM116-xxx) | n/a | `Radxa_CM3` (10 units, pins 1-300 = J69/J68/J1) | **`Radxa_CM3_Carrier`** (3× Hirose DF40C-100DS-0.4V, 1.5 mm stack), `Radxa_CM3_Carrier_DF40HC3.0` (3.0 mm stack) | Radxa PCBA + DF40C STEP |
| SoC | Hirose DF40 single connectors | n/a | (none; use a generic 2x50 symbol if needed) | `Hirose_DF40C-100DS-0.4V_2x50_P0.4mm_Vertical`, `Hirose_DF40HC3.0-100DS-0.4V_2x50_P0.4mm_Vertical` | DF40C yes / DF40HC3.0 none |
| USB | ElecSuper RCLAMP0522P-ES (2-line ESD) | C19170902 | `RCLAMP0522P-ES` | **`ElecSuper_DFN-6_1x1.6mm_P0.5mm`** | yes |
| USB | Murata DLW21SN900SQ2L (USB CMC) | C97856 | `DLW21SN900SQ2L` (ref FL) | **`DLW21SN900SQ2L_0805`** | yes |
| Power | TI BQ25601DRTWR (charger, BC1.2 D+/D-) | C2859691 | `BQ25601DRTWR` | **`TI_RTW_WQFN-24-1EP_4x4mm_P0.5mm_EP2.7x2.7mm_ThermalVias`** | yes |
| Power | TI TPS61023DRLR (boost) | C919459 | `TPS61023DRLR` | **`Texas_DRL0006A_SOT-563-6_1.2x1.6mm_P0.5mm`** | yes |
| Power | TI TPS62840DLCR (buck) | C2071859 | `TPS62840DLCR`; `TPS62840YBGR` (different pinout); `TPS62841DGRR` (TPS62841DGRR/TPS62842DGRR, same pinout) | **`Texas_DLC0008B_VSON-HR-8_1.5x2mm_P0.5mm`**; `Texas_YBG0006_DSBGA-6_…`; `Texas_DGR0008A_HVSSOP-8-1EP_…` | yes |
| Power | TI LP5907SNX-3.3/NOPB (LDO) | C133572 | `LP5907` (DQN); `LP5907_DBV`; `LP5907_DSBGA` | **`TI_DQN0004A_X2SON-4-1EP_1x1mm_P0.65mm_EP0.48x0.48mm`**; `TI_DBV0005A_SOT-23-5`; `TI_YKE0004_…` (primary for DSBGA), `TI_YKM0004_…`, `TI_YKG0004_…` (filters) | yes |
| Power | TI TPS22918DBVR (load switch) | C131941 | `TPS22918DBVR` | **`TPS22918DBVR_SOT23-6`** | yes |
| Power | TI TPS61088RHLR (10 A synchronous boost, 2.7-12 V in, 4.5-12.6 V out) | C87357 | `TPS61088` (1 VCC, 2 EN, 3 FSW, 4-7 SW, 8 BOOT, 9 VIN, 10 SS, 11-12 NC, 13 MODE, 14-16 VOUT, 17 FB, 18 COMP, 19 ILIM, 20 AGND, 21 PGND/EP) | **`Texas_VQFN-RHL-20`** | yes (TI RHL0020A.stp) |
| Power | Maxim MAX17055ETB+ (fuel gauge) | C402925 | `MAX17055ETB` (TDFN-10); `MAX17055EWL` (WLP-9, different pin names) | **`MAX17055ETB_TDFN10`**; `MAX17055EWL_WLP9` | yes (generated envelopes) |
| Screen | Newhaven Display NHD-3.5-640480EF-MSXP (3.5" 640x480 IPS, FL7703NI, MIPI DSI 1-4 lanes, no touch) | Connector: Hirose FH12A-40S-0.5SH(55), LCSC C506795 | `NHD-3.5-640480EF-MSXP` (ref DS; pad n = FPC pin n) | **`Hirose_FH12A-40S-0.5SH_1x40-1MP_P0.50mm_Horizontal`** (40-pin 0.5 mm top-contact ZIF) | None (Hirose FH12A STEP is download-gated; display body not modelled) |
| Screen | TI TPS61160DRVR (white-LED boost driver; **drives the NHD-3.5-640480EF-MSXP 2x6 LED backlight**); TPS61161DRVR (38 V OVP) shares the pinout, set Value. RSET (FB to GND) = VFB / ILED = 0.2 V / 0.040 A = **5.0 Ω** (5.1 Ω E24 gives 39.2 mA) | n/a | `TPS61160` (1 FB, 2 COMP, 3 GND, 4 SW, 5 CTRL, 6 VIN, 7 EP) | **`TI_DRV0006A_WSON-6-1EP_2x2mm_P0.65mm_EP1x1.6mm`** | yes (stock KiCad WSON-6-1EP_2x2mm_P0.65mm_EP1x1.6mm) |
| SoC | SHOU HAN TF-CARD H1.8 (microSD push-push socket, card detect); TF-CARD-Gold H1.8 (C7529390) shares the drawing | C7529389 | `TF-CARD_H1.8` (ref J; 1 DAT2, 2 CD/DAT3, 3 CMD, 4 VDD, 5 CLK, 6 VSS, 7 DAT0, 8 DAT1, CD card detect, G detect ground, SH 3 shell pads) | **`SHOU_HAN_TF-CARD_H1.8_microSD_PushPush`** | EasyEDA/LCSC STEP (repositioned) |
| Power | AO8814 common-drain dual N-MOSFET (battery protection) | C357843 (AOS, TSSOP-8) | `AO8814` (ref Q, both FETs drawn) | **`AOS_TSSOP-8_4.4x3mm_P0.65mm`** | yes (stock TSSOP-8_4.4x3mm) |

### Not included
* **XLH736045.158400I (LCSC C1670055)** is not a USB connector. It is a Renesas XL 45.1584 MHz LVCMOS XO (7050 JU6), the 44.1 kHz-family audio MCLK, so it was left out with the other clocks. SX3M49.152M20F30TNN was left out for the same reason.
* **TLV6700** is the DC-fault window comparator on the headphone rails (sheet 07b), which is analog protection rather than power path. It stays in `analog_path_footprints`.
* **No USB-C receptacle, battery connector, or power connector exists in AlexParts.** The project's USB-C part is SHOU HAN TYPE-C 16PIN 2MD(073) (LCSC C2765186), which hasn't been built. The battery connector (BT1) has no MPN yet.
* Other parts used by these groups that were never built as verified libraries: **DW01A** (battery-protection controller paired with the AO8814: DW01A OD -> G1 (pin 4, discharge FET), OC -> G2 (pin 5, charge FET), S1 to cell -, S2 to pack -; stock `Battery_Management:DW01A` + SOT-23-6 exist), **SMF12A** VBUS TVS (stock `Diode:SMF12A`).
* Analog/audio parts, relays, jacks, and UI switches (SKRHABE010, EVQ-WK4001) were left out as instructed.

## Changes compared with the source builds
* **Symbols re-laid-out** at 5.08 mm pitch with group gaps (power top / ground bottom; pin numbers, names and electrical types unchanged, which `tools/build.py` asserts against the AlexParts source): RCLAMP0522P-ES, DLW21SN900SQ2L, BQ25601DRTWR, TPS61023DRLR, TPS62840DLCR, TPS62840YBGR, TPS62841DGRR, TPS22918DBVR, MAX17055ETB/EWL. The AlexParts versions used 2.54 mm and small bodies, and on MAX17055 the BATT name overlapped THRM.
* **DLW21SN900SQ2L** is now drawn as a common-mode choke with two windings, 1-4 and 2-3, and phase dots on 1 and 2. It was a plain numbered box.
* **RCLAMP0522P-ES**: NC 5/6 are now visible. They sit 0.10 mm from IO1/IO2, so you can tie them for flow-through routing.
* **TPS62842DGRR** (a derived symbol) was merged into `TPS62841DGRR` because the pinout is identical. Set Value to TPS62842DGRR if you use that part.
* **MAX17055**: the symbols were renamed to `MAX17055ETB` / `MAX17055EWL`, with Values `…+`. CSP, which is the IC ground per the datasheet pin table, is now on the bottom. The TDFN EP (pad 0) is typed passive, since the datasheet says to connect EP to CSP.
* **AO8814** (AOS, LCSC C357843; replaces FS8205A): 20 V / 7.5 A common-drain dual N-MOSFET, Rds(on) < 18 mOhm @ 4.5 V, Vgs +-12 V, ESD protected. TSSOP-8 is the only package (AO8814L = green ordering option, electrically identical, same package). Pinout from DS Rev 5.1 p1: 1 D1/D2, 2 S1, 3 S1, 4 G1, 5 G2, 6 S2, 7 S2, 8 D1/D2 (duplicates stacked). Symbol `AO8814` is one unit with both NMOS + body diodes drawn, shared drain on top, G1 left, G2 right, S1/S2 bottom. Footprint `AOS_TSSOP-8_4.4x3mm_P0.65mm` = AOS PO-00003 rev H recommended land: pads 0.40 x 1.00 mm, pitch 0.65, outer span 6.00 (pad centres +-2.50), 0.25 mm pad gap; body D 2.9-3.1, E 4.3-4.5, E1 6.40 BSC (MO-153AA). STEP = KiCad stock TSSOP-8_4.4x3mm_P0.65mm. AOS publishes no SPICE model, so it is exclude_from_sim. AOS lists the part as **Last Time Buy**. Pinout matches the Fortune FS8205A TSSOP-8 but **not** the TECH PUBLIC SOT-23-6 FS8205A (C2830320) - a board laid out for the SOT-23-6 part needs a new footprint and re-route.
* **TF-CARD H1.8 microSD (C7529389), new:** the earlier attempt missed it, but page 1 of the LCSC/SHOU HAN PDF (drawing dated 2008-05-16) has a dimensioned "RECOMMENT PC BOARD LAYOUT" and pin table. The footprint is built from that drawing: 9 signal pads (1-8, CD) 0.70×1.60 mm at 1.10 mm pitch, G 1.20×1.40, front-right shell 1.60×1.40, two rear shell pads 1.20×2.20 at ±7.75 mm, and two Ø1.00 NPTH pegs. It matches the EasyEDA/LCSC footprint `TF-SMD_TF-CARD-H1.8` pad for pad. The STEP is the EasyEDA/LCSC model moved (0, −1.8, +1.95) mm so its contact tails land on the pads. The card-detect switch closes CD to G when a card is inserted. The SY variant (TF-CARD H1.8 SY, C7529391) has a different land pattern and is not included.
* **TPS61160 / TPS61161 (new, replaces TPS60230 on 2026-10-17):** TI SLVS791E (Nov 2007, rev. E July 2016). DRV (WSON-6 2x2 mm, DRV0006A) is the only package (orderables TPS61160DRVR/T, TPS61161DRVR/T; no DSBGA), so one symbol and one footprint. TPS61160 OVP 25-27 V (26 typ), TPS61161 37-39 V. Land = TI DRV0006A (4222173/C) example board layout: 6 pads 0.45x0.30 mm (R0.05) at 0.65 mm pitch, pad-centre columns 1.95 mm apart, EP 1.0x1.6 mm, NSMD mask 0.07; paste: EP two 1.0x0.7 apertures at y=+-0.45 (88 %, 0.125 mm stencil). Body 2.0 sq (1.9-2.1), 0.8 max. STEP = KiCad stock WSON-6-1EP_2x2mm_P0.65mm_EP1x1.6mm (the stock *footprint* uses a different IPC land and was not used). No TI model runnable in ngspice is shipped, so exclude_from_sim yes. **NHD backlight:** inductor from VIN to SW, Schottky from SW to LED_A (pin 2) with the output cap, LED_K (pin 1) to FB, RSET from FB to GND; ILED = VFB / RSET with VFB = 200 mV (Eq. 1), so 40 mA -> RSET = 5.0 Ω. OVP check (nLED x VLED(max) + 0.2 V <= VOVP(min)): 20.4 + 0.2 = 20.6 V <= 25 V, so TPS61160 is sufficient. CTRL high = full 200 mV; PWM on CTRL scales VFB (Eq. 2). **TPS60230 removed** (symbol, RGT0016A footprint, STEP, datasheet, previews).
* **TPS61088 (new, 2026-10-22):** TI SLVSCM8 — pinout from SLVSCM8A (May 2015), the newest English copy the box could download (ti.com returns 404 to this box; current is rev D, Aug 2021, not checked). RHL (VQFN-20, RHL0020A) is the only package (orderables TPS61088RHLR/RHLT), so one symbol and one footprint. Land = TI RHL0020A example board layout + stencil 4219071/A (05/2017, TI qfnd077, shipped as `TI_RHL0020A_4219071A_qfnd077.pdf`): 20 pads 0.60x0.24 mm (R0.05) at 0.5 mm pitch, long-side pad-centre columns 3.3 mm apart (x=+-1.65), short-side rows 4.3 mm apart (y=+-2.15) with pins 1/20 and 10/11 at x=+-0.75; EP 21 = 2.05x3.05 mm plus a 0.75 mm neck to y=+-1.925 and four 0.2x0.6 tie tabs at x=+-0.275, y=+-2.15 (PGND); NSMD mask; EP paste 6x 0.92x0.85 (75 %) + 2x 0.75x0.25, 0.1 mm stencil. The KiCad stock `Package_DFN_QFN:Texas_VQFN-RHL-20` matches this pad-for-pad, so it is reused (renamed into this lib, model repointed). Body 3.5x4.5 mm (3.4-3.6 x 4.4-4.6), 1.0 max. STEP = TI RHL0020A.stp (webench CAD, 2015-02-26), Y-up in the file so the footprint rotates it -90 about X. NC 11/12 have no internal connection; TI says tie them to the ground plane. No ngspice-tested model, so exclude_from_sim yes. KiCad stock also has `Texas_VQFN-RHL-20_ThermalVias` if you want vias in the EP.
* **LP5907** comes from `analog_path_footprints`, which has TI land patterns and one symbol per pinout. The older AlexParts set (4 symbols, stock-clone footprints) was not used.
* **Footprint fixes:**
  * 5 AlexParts footprints had no silkscreen. TPS22918DBVR_SOT23-6 is now the stock SOT-23-6 (identical pads, checked). MAX17055EWL_WLP9 had its stock outline and pin-1 triangle moved back from F.Fab to F.SilkS. MAX17055ETB_TDFN10 and DLW21SN900SQ2L_0805 got new silk at least 0.19 mm from the pads, plus a pin-1 mark.
  * The courtyards of MAX17055ETB_TDFN10 (±1.25 → ±1.60 mm) and DLW21SN900SQ2L_0805 (±1.25 → ±1.55 mm) cut through the pads and were grown.
  * On the Texas_DGR0008A silk, the top and bottom lines touched the 2.2×3.1 mm EP. They were split around it and now clear it by ≥0.2 mm.
  * Legacy `fp_text reference/value` were converted to KiCad 8 properties. KiCad 9 `(hide yes)` tokens were normalised to KiCad 8 `hide`. The 4 KiCad-9-format (20241229) footprints were re-tagged 20240108 after a token audit.
* The Radxa CM3 symbol's filter changed from `Radxa?CM3*` to `Radxa_CM3_Carrier*`, so the chooser offers both stack heights.

## Caveats (carried over from the verified builds)
* **Fine-pitch TI/Maxim/ElecSuper land patterns need a board clearance below 0.2 mm:**
  * RCLAMP0522P-ES: 0.10 mm (IO↔NC).
  * LP5907 DQN: 0.12 mm (pad↔EP).
  * MAX17055EWL WLP: 0.155 mm.
  * LP5907 DSBGA: 0.17 mm.
  * TPS62840 YBG: 0.17 mm.
  * Everything else is ≥0.20 mm.
* **NHD-3.5-640480EF-MSXP interface** (Newhaven spec Rev 4, 2024-12-07; drawing Rev 1A): 40-pin FPC, 0.5 mm pitch (P0.5×39 = 19.5), finger width 0.3 mm, 0.3 ± 0.05 mm thick at the contacts, tail width 20.5 ± 0.1 mm, PI stiffener 3.5 ± 0.3 mm, tail length 55.9 ± 0.5 mm from the panel. VDD 2.5-3.3 V (3.0 V typ, 50 mA typ). FL7703NI driver, MIPI DSI (1 clock + up to 4 data lanes) with T_IM = 0; T_IM = 1 selects a 9-bit SPI test mode on CSX/DCX/SCL/SDA, which must be NC when T_IM = 0. IM1/IM0/LANSEL set lane order and polarity swap (IM1 = 1, IM0 = 0, LANSEL = 0 gives straight D0-D3, P/N). For 3 lanes tie D3P/N to VSS; for 2 lanes tie D2 and D3 to VSS. Pins 3, 6, 11, 28 and 36-40 are NC (37-40 are labelled NC(XR/YD/XL/YU) on the drawing, unused resistive-touch positions). Newhaven only says "40pin 0.5mm pitch FFC connector" and names no MPN.
  * Symbol: VDD on top; VSS 4/12/15/18/21/24/27 stacked on the bottom; left: RESX, mode straps (T_IM/IM1/IM0/LANSEL), SPI test-mode pins (CSX/DCX/SCL/SDA), then the NC block; right: DSI clock pair, data pairs D0-D3 (D0 bidirectional for LP reverse/BTA), VOUT/HOUT sync outputs, then LED_A / LED_K. exclude_from_sim yes.
* **Contact side / fold, and why top contact:** the drawing's side view labels the tail's two faces: "Stiffener" on the front (viewing-side) face and "Contact Side" on the rear face. The front view shows the stiffener grid over the tail end, and the back view shows the exposed fingers (pin 1 at left), which agrees. The drawing shows the tail flat, but at 55.9 mm on a 63.9 mm tall module it is meant to fold 180° behind the panel. After that fold the rear face turns up, so on a PCB under the display the fingers face away from the board, which needs a **top-contact** connector. Placed with its FPC entry toward the fold edge, pad n = FPC pin n (no mirroring). **If you run the tail flat (unfolded) to a board beyond the panel edge instead, the fingers face down and you need a bottom-contact FH12-40S-0.5SH(55) with the pin order reversed (pad p = FPC pin 41 − p). This symbol does not cover that case.**
* **FH12A-40S-0.5SH(55)** (LCSC C506795, about 15.8k in stock on 2026-10-15) is marked "not recommended for new design" on Hirose's product page but is still stocked. Its land is Hirose's FH12 catalog table, which is shared by the 0.5 mm bottom- and top-contact types (A 19.5, B 25.1, C 21.5, pads 0.3 × 1.3, MP 1.8 × 2.2). It is identical to KiCad's stock FH12-40S land, which `build.py` asserts pad by pad; only the fab body (A = 24.1) and silk were widened. Newhaven names no connector, so the existing FH12A-40S top-contact part was kept. The NHD tail matches the pitch (0.5), pin count (40) and finger width (0.3); its thickness is 0.3 ± 0.05 versus Hirose's 0.3 ± 0.03 spec, so a tail at the extreme of Newhaven's tolerance is slightly outside Hirose's window. The `MP` pads are mechanical with no symbol pin.
* **Backlight (driven by the TPS61160):** 12 white LEDs as 2 parallel strings of 6 in series between LED_A (pin 2) and LED_K (pin 1). VLED is 19.2 V typ (16.8-20.4 V) at 40 mA, and ILED is 30 / 40 / 50 mA min / typ / max for the whole array; Newhaven says to drive it by current, not voltage. The earlier TPS60230 charge pump could not drive this ~19 V series-string backlight, so it was replaced by the TPS61160 boost driver (see above).
* **Radxa CM3:** with DF40C (1.5 mm stack) no components are allowed under the module. With DF40HC3.0, parts up to 1.5 mm tall are allowed (a Cmts.User note), so that carrier's courtyard covers only the connectors. Unit 3 (IO, 63 pins) merges the old I2C/SPI/UART, GPIO/PWM/ADC and Audio units (2026-10-20). Every GPIO pin there is named `GPIOx_yn/alt functions` in the column order of the Radxa CM3 datasheet Appendix C (Tables 46-48). Names longer than 48 characters keep only GPIO + I2C/SPI/I2S/UART/PWM/PDM/SPDIF/AUDIOPWM/HDMITX/PCIE20/SDMMC0 functions; the dropped camera/EBC/VOP/ISP/GMAC/SDMMC2/SATA functions per pin are listed in `verify/cm3_io_rename.json`. The SARADC and analog audio pins have no GPIO and keep their names. Other units keep Radxa's names, typos included. The single DF40HC3.0 footprint has no 3D model.
* **BQ25601DRTWR:** 9 thermal vias (0.3 mm), which should be tented or plugged per your fab. It is not pin-compatible with the plain BQ25601 (PSEL/PG).
* **TPS62840:** TPS62840 itself comes only in DLC and YBG. DGR is TPS62841/TPS62842 only. The DGR EP paste is sized for a 0.125 mm stencil, and TI's optional thermal vias are not placed.
* **MAX17055 TDFN** land is IPC-nominal, because Maxim's land drawing 90-100007 wasn't public. **Review it.** The WLP is a stock clone. Both STEPs are generated envelopes.
* **RCLAMP0522P-ES** has no VBUS pin. ElecSuper gives no land pattern, so it was derived from Semtech's RClamp0522P.

## Verification (KiCad 9.0.2 kicad-cli, `bash tools/run_all_checks.sh`)
* `kicad-cli sym upgrade` and `kicad-cli fp upgrade --force` load and re-save all 19 symbols and 24 footprints without errors. Pins and pads are unchanged after re-save.
* No differently named pins share a point. All pins are on the 1.27 mm grid. Every symbol's primary footprint and **every footprint matched by its `ki_fp_filters`** contains all the symbol's pin numbers. Every symbol is `exclude_from_sim yes`. Every Datasheet field resolves.
* Every 3D path resolves (the Radxa carrier has 4 models). The footprints without a model are the single DF40HC3.0 connector and the FH12A-40S (Hirose's STEP download is gated, and the stock KiCad FH12 STEP is the bottom-contact body). No display body STEP is included.
* Courtyard and silk check: all copper is inside the courtyard, and all silk is ≥0.14 mm from copper.
* DRC test board (every footprint, every pad number on its own net):
  * 0.20 mm: 38 clearance errors (39 counting the stock silk warning), all inside the fine-pitch footprints listed above.
  * 0.15 mm: 7, only RCLAMP and LP5907 DQN.
  * 0.10 mm: 0.
  * One cosmetic `silk_overlap` warning (stock SOT-23-6 pin-1 triangle vs a 3-digit reference).
  * Expected "unconnected" items: the two FH12A MP pads, and the three TF-CARD SH shell pads.
* Symbol, footprint and 3D previews (`previews/`) were checked visually.

## Sources and datasheet revisions (all in `datasheets/`)
| Part | Document |
|---|---|
| Radxa CM3 | Radxa CM3 datasheet rev 1.2; CM3 schematic v1.322; Hirose DF40 catalog 2012.3e |
| NHD-3.5-640480EF-MSXP | Newhaven NHD-3.5-640480EF-MSXP product specification Rev 4 (2024-12-07), newhavendisplay.com/content/specs/NHD-3.5-640480EF-MSXP.pdf; Hirose FH12 series catalog (Sep 2026) top-contact drawing and recommended land table |
| RCLAMP0522P-ES | ElecSuper datasheet Rev 1.3; Semtech RClamp0522P (2011-02-23) for the land pattern |
| DLW21SN900SQ2L | Murata reference specification |
| BQ25601D | TI SLUSDA2B (Feb 2022) |
| TPS61023 | TI SLVSF14B (Aug 2020) |
| TPS62840 | TI SLVSEC6D (Mar 2020) |
| LP5907 | TI SNVS798Q (Jul 2025) |
| TPS22918 | TI datasheet Rev C |
| MAX17055 | Maxim 19-8726 Rev 0 (1/17) |
| TF-CARD H1.8 | SHOU HAN TF-CARD H1.8 specification Rev A/0 with drawing 2008-05-16 (LCSC C7529389 PDF, https://www.lcsc.com/datasheet/C7529389.pdf) |
| TPS61160 / TPS61161 | TI SLVS791E (Nov 2007, rev. July 2016), https://www.ti.com/lit/ds/symlink/tps61160.pdf; DRV0006A outline/land 4222173/C (11/2025) |
| TPS61088 | TI SLVSCM8A (May 2015) pinout, https://www.ti.com/lit/ds/symlink/tps61088.pdf (current rev D not downloadable here); RHL0020A outline/land/stencil 4219071/A (05/2017), qfnd077 Rev N |
| AO8814 | AOS AO8814 datasheet Rev 5.1 (April 2024), https://www.aosmd.com/res/datasheets/AO8814.pdf; AOS TSSOP8 package outline PO-00003 rev H, https://www.aosmd.com/res/packaging_information/TSSOP8.pdf |

**Delivery:** the PDFs make one zip exceed the 25 MB chat limit, so they ship separately as `soc_footprints_datasheets.zip`. Unzip it into the same place as `soc_footprints.zip` and it fills `soc_footprints/datasheets/`, where the Datasheet fields point.

Datasheet PDFs were repacked losslessly with qpdf (object streams, recompressed flate) to keep the zip small.

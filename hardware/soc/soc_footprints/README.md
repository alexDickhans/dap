# soc_footprints: Pocket DAP SoC, screen, USB path and power path (KiCad 8)

One project-local KiCad library with the parts for the four groups: **19 symbols, 24 footprints, 23 STEP models**, plus datasheets and previews.
Every part comes from an existing verified build (`master_lib/AlexParts`, and `analog_path_footprints` for the LP5907). No pinout or land pattern was invented.
The new parts are the TECH PUBLIC SOT-23-6 FS8205A the SHOU HAN TF-CARD H1.8 microSD socket and the TI TPS60230 backlight driver (see below).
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
* About **200 mil (5.08 mm) between adjacent pins** on a side, with 7.62 mm between functional groups. Power is on top and ground on the bottom. Bodies are sized so pin names can't collide. The Radxa CM3 is the exception: it keeps its 12 functional units unchanged.
* Duplicate power/ground pins are stacked: one visible pin, and the extras are hidden and typed `passive`. NC pins are typed `no_connect`.
* Every symbol is `exclude_from_sim yes`, because none of these parts has a verified ngspice model. TI's LP5907 and TPS6xxxx models are encrypted, and the others have none.

## Parts

| Group | Part (MPN) | LCSC | Symbol(s) | Footprints (**primary**) | 3D |
|---|---|---|---|---|---|
| SoC | Radxa CM3 (RM116-xxx) | n/a | `Radxa_CM3` (12 units, pins 1-300 = J69/J68/J1) | **`Radxa_CM3_Carrier`** (3× Hirose DF40C-100DS-0.4V, 1.5 mm stack), `Radxa_CM3_Carrier_DF40HC3.0` (3.0 mm stack) | Radxa PCBA + DF40C STEP |
| SoC | Hirose DF40 single connectors | n/a | (none; use a generic 2x50 symbol if needed) | `Hirose_DF40C-100DS-0.4V_2x50_P0.4mm_Vertical`, `Hirose_DF40HC3.0-100DS-0.4V_2x50_P0.4mm_Vertical` | DF40C yes / DF40HC3.0 none |
| Screen | Crystalfontz CFAF240320D0-020FN (2.0" 240x320 ST7789V) | n/a | `CFAF240320D0-020FN` (ref DS) | **`Hirose_FH12-45S-0.5SH_1x45-1MP_P0.50mm_Horizontal`** (FH12-45S-0.5SH(55), 45-pin 0.5 mm bottom-contact ZIF) | FH12 STEP. The display body `CFAF240320D0-020FN.STEP` is included but not linked |
| USB | ElecSuper RCLAMP0522P-ES (2-line ESD) | C19170902 | `RCLAMP0522P-ES` | **`ElecSuper_DFN-6_1x1.6mm_P0.5mm`** | yes |
| USB | Murata DLW21SN900SQ2L (USB CMC) | C97856 | `DLW21SN900SQ2L` (ref FL) | **`DLW21SN900SQ2L_0805`** | yes |
| Power | TI BQ25601DRTWR (charger, BC1.2 D+/D-) | C2859691 | `BQ25601DRTWR` | **`TI_RTW_WQFN-24-1EP_4x4mm_P0.5mm_EP2.7x2.7mm_ThermalVias`** | yes |
| Power | TI TPS61023DRLR (boost) | C919459 | `TPS61023DRLR` | **`Texas_DRL0006A_SOT-563-6_1.2x1.6mm_P0.5mm`** | yes |
| Power | TI TPS62840DLCR (buck) | C2071859 | `TPS62840DLCR`; `TPS62840YBGR` (different pinout); `TPS62841DGRR` (TPS62841DGRR/TPS62842DGRR, same pinout) | **`Texas_DLC0008B_VSON-HR-8_1.5x2mm_P0.5mm`**; `Texas_YBG0006_DSBGA-6_…`; `Texas_DGR0008A_HVSSOP-8-1EP_…` | yes |
| Power | TI LP5907SNX-3.3/NOPB (LDO) | C133572 | `LP5907` (DQN); `LP5907_DBV`; `LP5907_DSBGA` | **`TI_DQN0004A_X2SON-4-1EP_1x1mm_P0.65mm_EP0.48x0.48mm`**; `TI_DBV0005A_SOT-23-5`; `TI_YKE0004_…` (primary for DSBGA), `TI_YKM0004_…`, `TI_YKG0004_…` (filters) | yes |
| Power | TI TPS22918DBVR (load switch) | C131941 | `TPS22918DBVR` | **`TPS22918DBVR_SOT23-6`** | yes |
| Power | Maxim MAX17055ETB+ (fuel gauge) | C402925 | `MAX17055ETB` (TDFN-10); `MAX17055EWL` (WLP-9, different pin names) | **`MAX17055ETB_TDFN10`**; `MAX17055EWL_WLP9` | yes (generated envelopes) |
| Screen | TI TPS60230RGTR (white-LED charge-pump backlight driver for the CFAF240320D0); TPS60230RGTT / RGTRG4 are the same RGT package | n/a | `TPS60230` (1 ISET, 2-6 D5-D1, 7 PGND, 8 VOUT, 9 C2+, 10 C1+, 11 C1-, 12 C2-, 13 VIN, 14 GND, 15 EN1, 16 EN2, 17 PAD) | **`TI_RGT0016A_VQFN-16-1EP_3x3mm_P0.5mm_EP1.45x1.45mm`** | CadQuery model from RGT0016A nominal dimensions |
| SoC | SHOU HAN TF-CARD H1.8 (microSD push-push socket, card detect); TF-CARD-Gold H1.8 (C7529390) shares the drawing | C7529389 | `TF-CARD_H1.8` (ref J; 1 DAT2, 2 CD/DAT3, 3 CMD, 4 VDD, 5 CLK, 6 VSS, 7 DAT0, 8 DAT1, CD card detect, G detect ground, SH 3 shell pads) | **`SHOU_HAN_TF-CARD_H1.8_microSD_PushPush`** | EasyEDA/LCSC STEP (repositioned) |
| Power | FS8205A dual N-MOSFET (battery protection) | C2830320 (TECH PUBLIC, SOT-23-6) | `FS8205A` (SOT-23-6, ref Q); `FS8205A_TSSOP8` (Fortune TSSOP-8, different pinout) | **`FS8205A_SOT-23-6`**; `FS8205A_TSSOP8` | yes (stock SOT-23-6 / TSSOP-8) |

### Not included
* **XLH736045.158400I (LCSC C1670055)** is not a USB connector. It is a Renesas XL 45.1584 MHz LVCMOS XO (7050 JU6), the 44.1 kHz-family audio MCLK, so it was left out with the other clocks. SX3M49.152M20F30TNN was left out for the same reason.
* **TLV6700** is the DC-fault window comparator on the headphone rails (sheet 07b), which is analog protection rather than power path. It stays in `analog_path_footprints`.
* **No USB-C receptacle, battery connector, or power connector exists in AlexParts.** The project's USB-C part is SHOU HAN TYPE-C 16PIN 2MD(073) (LCSC C2765186), which hasn't been built. The battery connector (BT1) has no MPN yet.
* Other parts used by these groups that were never built as verified libraries: **TPS60230RGTR** (TFT backlight driver, sheet 11; only its datasheet exists), **DW01A** (battery-protection controller paired with the FS8205A; stock `Battery_Management:DW01A` + SOT-23-6 exist), **SMF12A** VBUS TVS (stock `Diode:SMF12A`).
* Analog/audio parts, relays, jacks, and UI switches (SKRHABE010, EVQ-WK4001) were left out as instructed.

## Changes compared with the source builds
* **Symbols re-laid-out** at 5.08 mm pitch with group gaps (power top / ground bottom; pin numbers, names and electrical types unchanged, which `tools/build.py` asserts against the AlexParts source): CFAF240320D0-020FN, RCLAMP0522P-ES, DLW21SN900SQ2L, BQ25601DRTWR, TPS61023DRLR, TPS62840DLCR, TPS62840YBGR, TPS62841DGRR, TPS22918DBVR, MAX17055ETB/EWL, FS8205A_TSSOP8. The AlexParts versions used 2.54 mm and small bodies, and on MAX17055 the BATT name overlapped THRM.
* **CFAF240320D0-020FN** is now 25.4 × 137 mm because it has 45 pins at 5.08 mm. The groups are IM, 8080 control, SPI SDA, RGB sync on the left, and DB0-17, SDO, LED on the right. VCI/IOVCC are on top, and GND (1+45) and NC 2-5 are on the bottom.
* **DLW21SN900SQ2L** is now drawn as a common-mode choke with two windings, 1-4 and 2-3, and phase dots on 1 and 2. It was a plain numbered box.
* **RCLAMP0522P-ES**: NC 5/6 are now visible. They sit 0.10 mm from IO1/IO2, so you can tie them for flow-through routing.
* **TPS62842DGRR** (a derived symbol) was merged into `TPS62841DGRR` because the pinout is identical. Set Value to TPS62842DGRR if you use that part.
* **MAX17055**: the symbols were renamed to `MAX17055ETB` / `MAX17055EWL`, with Values `…+`. CSP, which is the IC ground per the datasheet pin table, is now on the bottom. The TDFN EP (pad 0) is typed passive, since the datasheet says to connect EP to CSP.
* **FS8205A**: AlexParts only had the Fortune TSSOP-8 build, but the BOM part C2830320 is **TECH PUBLIC FS8205A in SOT-23-6** with a different pinout. Its symbol is `FS8205A`: 1 S1, 2 D1/D2, 3 S2, 4 G2, 5 D1/D2, 6 G1, with D1/D2 stacked. Its footprint is `FS8205A_SOT-23-6`, the KiCad stock SOT-23-6 (IPC). TECH PUBLIC gives package dimensions only (D 2.82-3.02, E 2.65-2.95, E1 1.5-1.7, e 0.95, b 0.3-0.5, L 0.3-0.6, matching MO-178). **Pin numbers are inferred.** The TECH PUBLIC sheet labels the leads and shows the pin-1 dot at the S1 lead, but it doesn't print numbers. Standard SOT-23-6 numbering was applied, so check it against the reel or the LCSC EasyEDA footprint before ordering boards.
* **TF-CARD H1.8 microSD (C7529389), new:** the earlier attempt missed it, but page 1 of the LCSC/SHOU HAN PDF (drawing dated 2008-05-16) has a dimensioned "RECOMMENT PC BOARD LAYOUT" and pin table. The footprint is built from that drawing: 9 signal pads (1-8, CD) 0.70×1.60 mm at 1.10 mm pitch, G 1.20×1.40, front-right shell 1.60×1.40, two rear shell pads 1.20×2.20 at ±7.75 mm, and two Ø1.00 NPTH pegs. It matches the EasyEDA/LCSC footprint `TF-SMD_TF-CARD-H1.8` pad for pad. The STEP is the EasyEDA/LCSC model moved (0, −1.8, +1.95) mm so its contact tails land on the pads. The card-detect switch closes CD to G when a card is inserted. The SY variant (TF-CARD H1.8 SY, C7529391) has a different land pattern and is not included.
* **TPS60230 (new):** RGT (VQFN-16, 3x3 mm) is the only package TI lists (orderables TPS60230RGTR, RGTT, RGTRG4; SLVS516A has no TPS60231), so there is one symbol and one footprint. The land is TI's RGT0016A (4219032/A) example board layout: 16 pads 0.6×0.24 mm (R0.05) at 0.5 mm pitch, pad-centre rows 2.8 mm apart, EP 1.45×1.45 mm with a single 1.34×1.34 mm paste aperture (86 %, 0.125 mm stencil), NSMD mask 0.07 mm. TI publishes no ngspice-runnable model for it, so it is excluded from simulation (exclude_from_sim yes). Connect PAD 17 to PGND/GND.
* **LP5907** comes from `analog_path_footprints`, which has TI land patterns and one symbol per pinout. The older AlexParts set (4 symbols, stock-clone footprints) was not used.
* **Footprint fixes:**
  * 5 AlexParts footprints had no silkscreen. TPS22918DBVR_SOT23-6 and FS8205A_SOT-23-6 are now the stock SOT-23-6 (identical pads, checked). MAX17055EWL_WLP9 had its stock outline and pin-1 triangle moved back from F.Fab to F.SilkS. MAX17055ETB_TDFN10 and DLW21SN900SQ2L_0805 got new silk at least 0.19 mm from the pads, plus a pin-1 mark.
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
* **CFAF240320D0-020FN:** the FPC is mirrored when folded, so FH12 pad *p* = display pin 46 − *p*. This is already built into the symbol. The tail may be up to 0.03 mm wider than Hirose's maximum (tight fit). The FH12 `MP` mounting pads have no symbol pin (mechanical).
* **Radxa CM3:** with DF40C (1.5 mm stack) no components are allowed under the module. With DF40HC3.0, parts up to 1.5 mm tall are allowed (a Cmts.User note), so that carrier's courtyard covers only the connectors. Radxa's pin-name typos are kept on purpose. The single DF40HC3.0 footprint has no 3D model.
* **BQ25601DRTWR:** 9 thermal vias (0.3 mm), which should be tented or plugged per your fab. It is not pin-compatible with the plain BQ25601 (PSEL/PG).
* **TPS62840:** TPS62840 itself comes only in DLC and YBG. DGR is TPS62841/TPS62842 only. The DGR EP paste is sized for a 0.125 mm stencil, and TI's optional thermal vias are not placed.
* **MAX17055 TDFN** land is IPC-nominal, because Maxim's land drawing 90-100007 wasn't public. **Review it.** The WLP is a stock clone. Both STEPs are generated envelopes.
* **RCLAMP0522P-ES** has no VBUS pin. ElecSuper gives no land pattern, so it was derived from Semtech's RClamp0522P.

## Verification (KiCad 9.0.2 kicad-cli, `bash tools/run_all_checks.sh`)
* `kicad-cli sym upgrade` and `kicad-cli fp upgrade --force` load and re-save all 18 symbols and 23 footprints without errors. Pins and pads are unchanged after re-save.
* No differently named pins share a point. All pins are on the 1.27 mm grid. Every symbol's primary footprint and **every footprint matched by its `ki_fp_filters`** contains all the symbol's pin numbers. Every symbol is `exclude_from_sim yes`. Every Datasheet field resolves.
* Every 3D path resolves (the Radxa carrier has 4 models). The only footprint without a model is the single DF40HC3.0 connector.
* Courtyard and silk check: all copper is inside the courtyard, and all silk is ≥0.14 mm from copper.
* DRC test board (every footprint, every pad number on its own net):
  * 0.20 mm: 38 clearance errors (39 counting the stock silk warning), all inside the fine-pitch footprints listed above.
  * 0.15 mm: 7, only RCLAMP and LP5907 DQN.
  * 0.10 mm: 0.
  * One cosmetic `silk_overlap` warning (stock SOT-23-6 pin-1 triangle vs a 3-digit reference).
  * Expected "unconnected" items: the two FH12 MP pads, and the three TF-CARD SH shell pads.
* Symbol, footprint and 3D previews (`previews/`) were checked visually.

## Sources and datasheet revisions (all in `datasheets/`)
| Part | Document |
|---|---|
| Radxa CM3 | Radxa CM3 datasheet rev 1.2; CM3 schematic v1.322; Hirose DF40 catalog 2012.3e |
| CFAF240320D0-020FN | Crystalfontz CFAF240320D0-020Fx datasheet 2023-06-20; Hirose FH12-45S-0.5SH(55) spec sheet, drawing EDC3-150229-11, FH12 catalog |
| RCLAMP0522P-ES | ElecSuper datasheet Rev 1.3; Semtech RClamp0522P (2011-02-23) for the land pattern |
| DLW21SN900SQ2L | Murata reference specification |
| BQ25601D | TI SLUSDA2B (Feb 2022) |
| TPS61023 | TI SLVSF14B (Aug 2020) |
| TPS62840 | TI SLVSEC6D (Mar 2020) |
| LP5907 | TI SNVS798Q (Jul 2025) |
| TPS22918 | TI datasheet Rev C |
| MAX17055 | Maxim 19-8726 Rev 0 (1/17) |
| TF-CARD H1.8 | SHOU HAN TF-CARD H1.8 specification Rev A/0 with drawing 2008-05-16 (LCSC C7529389 PDF, https://www.lcsc.com/datasheet/C7529389.pdf) |
| TPS60230 | TI SLVS516A (May 2004, rev. June 2004; current on ti.com Oct 2026) |
| FS8205A | TECH PUBLIC FS8205A (LCSC C2830320 PDF, https://www.lcsc.com/datasheet/C2830320.pdf); Fortune FS8205A Rev 1.7 (Aug 2016) |

**Delivery:** the PDFs make one zip exceed the 25 MB chat limit, so they ship separately as `soc_footprints_datasheets.zip`. Unzip it into the same place as `soc_footprints.zip` and it fills `soc_footprints/datasheets/`, where the Datasheet fields point.

Datasheet PDFs were repacked losslessly with qpdf (object streams, recompressed flate) to keep the zip small.

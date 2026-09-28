# AlexParts: merged KiCad master library

One library with every verified part: 21 parts, **35 symbols, 37 footprints, 36 3D models** and the datasheets.
Symbol file format is KiCad 8 (`20231120`). The footprints keep their original format tags (20240108 / 20241229).
Everything loads and re-saves cleanly in KiCad 9.0.2 (`kicad-cli sym/fp upgrade`).

```
AlexParts/
  AlexParts.kicad_sym      all symbols (Footprint fields = AlexParts:<footprint>)
  AlexParts.pretty/        all footprints (3D paths = ${KIPRJMOD}/AlexParts/AlexParts.3dshapes/<file>)
  AlexParts.3dshapes/      all STEP models
  datasheets/              datasheet PDFs (local Datasheet fields point here)
  sym-lib-table, fp-lib-table
  preview_overview.png     montage of 15 symbols
```

## How to import (project-local)
1. Copy the whole `AlexParts/` folder into your **project root**, so you have `<project>/AlexParts/AlexParts.kicad_sym`.
2. Then do one of these:
   * **Copy the tables:** copy `AlexParts/sym-lib-table` and `AlexParts/fp-lib-table` into the project root, next to the `.kicad_pro`.
     If the project already has these files, paste the `(lib ...)` line into them instead. Reopen the project.
   * **Or use the library managers:** *Preferences → Manage Symbol Libraries → Project Specific Libraries → +*,
     Nickname `AlexParts`, path `${KIPRJMOD}/AlexParts/AlexParts.kicad_sym`. Then *Manage Footprint Libraries → Project Specific Libraries → +*,
     Nickname `AlexParts`, path `${KIPRJMOD}/AlexParts/AlexParts.pretty`.
3. The nickname must be exactly `AlexParts`, because every symbol's Footprint field is `AlexParts:<name>`. 3D models and local datasheets resolve through `${KIPRJMOD}`, so nothing else needs configuring.

## Parts
Default footprints are in **bold**; the others are alternates you pick by hand.

| Part | Symbols | Footprints |
|---|---|---|
| Radxa CM3 | `Radxa_CM3` (12 units) | **`Radxa_CM3_Carrier`** (3× DF40C 1.5 mm stack), `Radxa_CM3_Carrier_DF40HC3.0` (3.0 mm stack), `Hirose_DF40C-100DS-0.4V_2x50_P0.4mm_Vertical`, `Hirose_DF40HC3.0-100DS-0.4V_2x50_P0.4mm_Vertical` (single connectors) |
| ES9038Q2M | `ES9038Q2M` | **`QFN-30-1EP_3x5mm_P0.4mm_EP1.8x3.8mm`** |
| XLH736045.158400I (LCSC C1670055) | `XLH736045.158400I` | **`Oscillator_SMD_IDT_JU6-6_7.0x5.0mm_P2.54mm`** |
| RCLAMP0522P-ES | `RCLAMP0522P-ES` | **`ElecSuper_DFN-6_1x1.6mm_P0.5mm`** |
| CFAF240320D0-020FN | `CFAF240320D0-020FN` | **`Hirose_FH12-45S-0.5SH_1x45-1MP_P0.50mm_Horizontal`** |
| ADG1412 | `ADG1412_RU`, `ADG1412_CP` | **`ADG1412_RU-16`**, **`ADG1412_CP-16-26`** |
| AQY212X | `AQY212X` | **`AQY212_SOP4`**, `AQY212_DIP4_SMD`, `AQY212_DIP4_THT` |
| TLV6700 | `TLV6700_DDC`, `TLV6700_DSE` | **`TLV6700_DDC`**, **`TLV6700_DSE`** |
| TPS22918DBVR | `TPS22918DBVR` | **`TPS22918DBVR_SOT23-6`** |
| MAX17055ETB | `MAX17055ETB_TDFN`, `MAX17055EWL_WLP` | **`MAX17055ETB_TDFN10`**, **`MAX17055EWL_WLP9`** |
| FS8205A | `FS8205A` | **`FS8205A_TSSOP8`** |
| DLW21SN900SQ2L | `DLW21SN900SQ2L` | **`DLW21SN900SQ2L_0805`** |
| BQ25601DRTWR | `BQ25601DRTWR` | **`TI_RTW_WQFN-24-1EP_4x4mm_P0.5mm_EP2.7x2.7mm_ThermalVias`** |
| LP5907SNX-3.3/NOPB | `LP5907SNX-3.3`, `LP5907MFX-3.3`, `LP5907UVX-3.3`, `LP5907A33YKM` (extends UVX-3.3) | **`Texas_X2SON-4_1x1mm_P0.65mm`**, **`SOT-23-5`**, **`Texas_YKE0004_…`**, **`Texas_YKM0004_…`**, `Texas_YKG0004_DSBGA-4_…` (no 3.3 V part) |
| SX3M49.152M20F30TNN (LCSC C2901591) | `SX3M49.152M20F30TNN` | **`Oscillator_SMD_SCTF_SX3M-4Pin_3.2x2.5mm`** |
| TPS61023DRLR | `TPS61023DRLR` | **`Texas_DRL0006A_SOT-563-6_1.2x1.6mm_P0.5mm`** |
| TPS62840DLCR | `TPS62840DLCR`, `TPS62840YBGR`, `TPS62841DGRR`, `TPS62842DGRR` (extends 41) | **`Texas_DLC0008B_VSON-HR-8_1.5x2mm_P0.5mm`**, **`Texas_YBG0006_DSBGA-6_…`**, **`Texas_DGR0008A_HVSSOP-8-1EP_…`** |
| PJ-619 (HRO) | `PJ-619` | none. **Symbol only** |
| SJ1-3515 (Same Sky / CUI) | `SJ1-3515` (THT, switch pins 4/5), `SJ1-3515-SMT-TR` (SMT, switch pins 10/11; also the -GR/-BE/-PI colour versions, change the Value) | **`Jack_3.5mm_CUI_SJ1-3515_Horizontal`** (THT), **`Jack_3.5mm_CUI_SJ1-3515-SMT-TR_Horizontal`** (SMT) |
| SKRHABE010 (Alps SKRH) | `SKRHABE010`, `SKRHADE010` (with guide bosses), `SKRHAAE010`, `SKRHACE010` (no bosses) | **`SW_Alps_SKRH_GuideBosses`** (AB/AD), **`SW_Alps_SKRH`** (AA/AC) |
| EVQ-WK4001 (Panasonic, obsolete) | `EVQ-WK4001`, `EVQ-WKA001` (thin H3.5 type) | **`RotaryEncoder_Panasonic_EVQWK4_EdgeDrive`**, **`RotaryEncoder_Panasonic_EVQWKA_EdgeDrive_H3.5mm`** |

Left out: C7529389, because it has no layout drawing.

## Caveats and assumptions (carried over from each part's README)
* **LP5907 (X2SON / DSBGA):** TI's land patterns have 0.09 to 0.12 mm pad gaps. Your board clearance rule must allow about **0.09 mm** (the default 0.2 mm cannot be met). The SOT-23-5 uses KiCad's IPC pads, not TI's example layout. YKG has no 3.3 V orderable. YCR was skipped because it has no drawing.
* **TPS62840:** the YBG (WCSP) pattern leaves **0.17 mm** between balls, so allow ≥0.17 mm clearance. The **DGR (HVSSOP-8) footprint and symbols are TPS62841DGRR/TPS62842DGRR only**; TPS62840 itself comes only in DLC and YBG. DGR EP paste is sized for a 0.125 mm stencil, and TI's optional thermal vias are not placed.
* **CFAF240320D0-020FN:** the FPC mapping is **reversed: FH12 pad _p_ = display pin 46 − _p_** (already built into the symbol). The display tail may be up to 0.03 mm wider than Hirose's maximum (tight fit only). `CFAF240320D0-020FN.STEP` (the display) is in `AlexParts.3dshapes/` but is not linked to any footprint.
* **PJ-619:** **symbol only.** HRO publishes no PCB layout (panel-mount M8 jack with wire-solder lugs). The Footprint field is empty and the description says so. There is no 3D model.
* **RCLAMP0522P-ES:** it has no VBUS pin. Pads 1↔6 and 2↔5 are only 0.10 mm apart (IO↔NC), so use a 0.1 mm clearance rule for this footprint or tie NC 5/6 to IO1/IO2 (flow-through). ElecSuper gives no land pattern, so it was derived from Semtech's.
* **ES9038Q2M:** the datasheet has no land pattern, so pads are IPC-calculated from the package tolerances. EP = pin 31 (DGND). The 3D model is generated.
* **Radxa CM3:** pins 1–300 = connectors J69/J68/J1 (J1 numbered 201–300). Radxa's pin-name typos are kept on purpose. With the DF40C (1.5 mm stack) no components are allowed under the module. With DF40HC3.0, parts up to 1.5 mm tall are allowed, but that is only a Cmts.User note. The single DF40HC3.0 connector footprint has no 3D model.
* **XLH736045.158400I:** the footprint is a clone of the stock JU6 footprint. The 3D model is generated (no stock model exists). OUT2 is hidden no_connect. The stock silk is about 0.12 mm from the pads.
* **MAX17055:** the TDFN land pattern is IPC-nominal because the Maxim 90-100007 land drawing wasn't public. **Review it.** WLP is a clone of the stock Maxim WLP-9. The STEP files are generated envelopes. The TDFN EP is pad/pin `0`.
* **AQY212X:** "AQY212X" is not an orderable MPN. The closest literal match is AQY212SX (SOP4). The STEP files are dimension-faithful envelopes.
* **BQ25601DRTWR:** the footprint is built from TI's land pattern with 9 thermal vias (0.3 mm drill), which should be tented or plugged per your fab. Don't mix it up with the stock BQ25601 (non-D) symbol, which has a different pinout.
* **TPS61023DRLR / SX3M / DLW21 / FS8205A / TPS22918 / TLV6700:** these are from datasheet or stock-clone land patterns. The SX3M and TPS61023 models are generated. TPS22918, TLV6700 DDC, ADG1412 RU and FS8205A reuse stock KiCad SOT-23-6/TSSOP geometry.
* **SJ1-3515:** THT and SMT number the switch terminals differently (4/5 vs 10/11), so each has its own symbol, and each symbol's filter matches only its own footprint. The THT board-edge line marks the body front face; the datasheet doesn't give one. The Ø8 nut is included only in the courtyard. The STEPs are the manufacturer's, unmodified. SMT pad X positions are measured to the inner pad edges, as the datasheet dimensions them. The THT footprint also fits SJ1-3515N.
* **SKRHABE010:** the 4 catalog MPNs share one pad layout and differ only in the boss holes (2 footprints). The frame tabs are unnumbered mechanical pads. The boss footprint defaults to `SKRHAB.STEP` and the no-boss one to `SKRHAA.STEP`. `SKRHAC.STEP`/`SKRHAD.STEP` (natural stem) are in `AlexParts.3dshapes/` but not linked; swap them in for the AC/AD parts.
* **EVQ-WK4001:** **obsolete** (Panasonic PDN 08/08/2014, last shipment 2015). **No 3D model** exists (Panasonic publishes none), so neither footprint has one. Panasonic gives no land pattern for EVQWK4, so its signal pads are **borrowed from Panasonic's EVQ-WKA001 recommended layout** (same terminal width, pitch and tip position); check them against the Panasonic spec if you have it. The **two SW1 terminals share one pad number** (one net, one SW1 symbol pin). **Connect the ESD pin to GND.** The wheel normally overhangs the board edge.
* **ADG1412:** RU (TSSOP) and CP (LFCSP) have different pin numbering, so pick the symbol that matches the package.

## Changes made while merging
* **Renames and dedupes:** none. All 35 symbol names and 37 footprint names were already unique, and no identical duplicates were found.
  Two 3D files have identical contents under different names (`TLV6700_DDC.step` and `TPS22918DBVR.step`, both the stock SOT-23-6). Both are kept.
* **ADG1412 EPAD fix:** the pin/pad check found a mismatch. `ADG1412_CP`'s EPAD pin was numbered `0`, but the footprint's exposed pad is `17`, so the EP would never connect. The symbol pin is now `17`.
  `ADG1412_RU` had an EPAD pin `0`, but the TSSOP has no exposed pad (datasheet Table 5: EPAD N/A for TSSOP), so that pin was removed.
* **ADG1412 symbol layout fix:** in both source symbols, S4 and D4 sat on the same point, so KiCad would short switch 4. S2/D2 were also outside the body.
  The pins were moved onto a clean 2.54 mm grid (S1/D1, S4/D4, S3/D3, S2/D2, NIC on the right; VDD on top; GND/VSS/EPAD on the bottom). Pin numbers, names and types are unchanged.
* The internal footprint names of 7 footprints (ADG1412 ×2, TLV6700 ×2, TPS22918, MAX17055 WLP, FS8205A) were stock names such as `SOT-23-6`. They were set to their file names, which KiCad uses as the library ID anyway.
* The LP5907 `SOT-23-5` referenced the stock `${KICAD9_3DMODEL_DIR}` model. The part zip bundled that file, so it now points to the local copy. No stock-path model references remain.
* The DLW21SN900SQ2L Datasheet field named a file that wasn't in the zip. It now points to `datasheets/Murata_DLW21SN900SQ2L_datasheet.pdf`. Other local-file Datasheet fields point to `${KIPRJMOD}/AlexParts/datasheets/…`, and URL fields are unchanged.
* `(embedded_fonts no)` (a KiCad 9 default) was removed so the files stay KiCad-8 readable.
* Symbols that already had `ki_fp_filters` still match their footprint. Symbols without filters (ADG1412, AQY212X, TLV6700, TPS22918, MAX17055, FS8205A, DLW21) were left without them.

## Verification (KiCad 9.0.2 kicad-cli)
* `kicad-cli sym upgrade` loads and re-saves all 35 symbols with no errors. `kicad-cli fp upgrade --force` does the same for all 37 footprints. Symbol SVG export gives 46 unit images (Radxa has 12 units).
* Every symbol's Footprint resolves to `AlexParts.pretty` (PJ-619 excepted). Symbol pin numbers ⊆ footprint pad numbers for every default footprint, and also for the alternates (Radxa DF40HC3.0 carrier, AQY212 DIP4 ×2, LP5907 YKG).
  Remaining exceptions: CFAF FH12 `MP` mounting pads have no symbol pin (mechanical, intended). Unnumbered pads (paste apertures, NPTH holes, thermal vias) are ignored.
* No symbol has two differently named pins on the same point. This check was added after the ADG1412 problem and confirmed against the original ADG1412 file.
* Every footprint model path resolves to a file in `AlexParts.3dshapes/`. Three footprints have no model (as supplied): `Hirose_DF40HC3.0-100DS-0.4V_2x50_P0.4mm_Vertical` and the two EVQ-WK4001/EVQ-WKA001 encoder footprints.
* Counts: 35 symbols and 37 footprints, equal to the source totals (0 deduplicated).
* KiCad 8 itself isn't installed on the build box, so KiCad 8 compatibility was checked only by auditing the tokens the files use.

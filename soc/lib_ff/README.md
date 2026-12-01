# pdap_ff – Pocket DAP Rev2 passives footprint library (KiCad 8/9)

Footprints: `pdap_ff.pretty`. Models: `pdap_ff.3dshapes` (referenced as `${KIPRJMOD}/lib_ff/pdap_ff.3dshapes/<name>.step`).
Generator: `tools/build_ff.py` (all numbers come from the datasheets in `datasheets/`). Previews: `previews/`.
Courtyard 0.25 mm (switch 0.5 mm), rounded up to 0.01 mm. F.Fab has the body outline and `${REFERENCE}`. Silk is kept at least 0.2 mm from copper.

| Ref | Footprint | Body (mm) | Pads | Source | STEP |
|---|---|---|---|---|---|
| L2 | L_Coilcraft_XEL4030 | 4.0x4.0, 3.10 max (-102) | 2x 0.98x3.40 at x ±1.675 (gap 2.37) | Coilcraft Doc 1321-5 rev 11/02/18 (the current Doc 1321 rev 02/19/26 has no drawing) | EasyEDA C5441341, 4.0x4.0x3.2 (0.1 mm over the -102 max) |
| L32 | L_Changjiang_FNR4030S | 4.0x4.0, 3.0 max | 2x 1.10x3.70 at x ±1.50 (gap 1.9) | CJiang FNR4030S datasheet via LCSC C167883, rev not stated | none: the only one available is FNR40XXS H2.6, which is wrong |
| L5,L6 | L_Sunlord_WPN4020H | 4.0x4.0, 2.0 max | 2x 1.10x3.70 at x ±1.50 (gap 1.9) | Sunlord WPN series, Revised 2021/08/16 | EasyEDA C98363, 4.0x4.0x1.91 |
| SW1 | SW_Slide_ShouHan_MSS22C02 | 7.15x3.55x1.5 + 2.0 actuator | 6x 0.80x1.10, pitch 2.5, rows y ±2.8; 2x NPTH Ø0.9 at x ±1.5 | SHOU HAN MSS22C02 spec 2nd ed. 2020-06-17 (LCSC C2858291) | EasyEDA C2858291, 7.2x6.2 (with terminals), z to 3.5 |

Skipped (an existing footprint matches): L3 SRP6540 -> `pdap_custom:L_Bourns_SRP6540`; F1 -> `Fuse:Fuse_1206_3216Metric`;
L4 -> `Inductor_SMD:L_Murata_DFE201610P`; Y1 -> a stock 2.5x2.0 4-pin oscillator / `analog_path_footprints` MSTM 2520.
Y1 MST8011AI (LCSC C49374594): MSTM datasheet V1.0 2025.02.14 (drawing POD-PQFN-001-M2520-001 A01) recommends 4 pads 1.10x1.00 at 1.9 x 1.5 mm c-c.
Stock `Oscillator:Oscillator_SMD_SiT_PQFN-4Pin_2.5x2.0mm` matches exactly (pads 1.1x1.0 at ±0.95/±0.75, pin 1 bottom-left, CCW) -> no new footprint.
U13 MAX17055: out of scope for this library (dropped by request).

## SW_Dome_4mm_Ring (SW2-SW6, HYP 600-415S-150) - EE Bot DESIGN DEFAULT, NOT AN HYP SPEC
HYP drawing 600-0000-000 rev F gives the dome only (D=4.0 mm) and has no PCB pad or vent. These pads are an EE Bot design default:
pad 1 = centre Ø1.6; pad 2 = GND ring ID 2.2 / OD 4.6 (0.3 mm gap); mask open over both, no paste, no vent.
Pad numbers match io/pdap.kicad_sym `SW_Dome` (pins 1, 2). Silk Ø5.2, F.Fab Ø4.0 dome, courtyard Ø5.6 (0.5 mm). No STEP.
`pdap_ff.kicad_sym` is empty because every symbol needed already exists (Device:L, io/pdap MSS22C02G2, SW_Dome, MAX17055ETB).

## J1 USB_C_Receptacle_ShouHan_TYPE-C-16PIN-2MD-073 (Shou Han TYPE-C 16PIN 2MD(073), LCSC C2765186)
Source: Shou Han spec "TYPE-C 16PIN 2MD(073)" rev A, page 1 recommended PCB layout (datasheets/TYPEC_2MD073_lcsc.pdf).
- 16 SMD pads, 1.15 mm long (y 4.17-5.32 from rear-slot centre). A1/B12, A4/B9, A9/B4, A12/B1 are 0.60 wide at x ±3.20/±2.40. The other 8 are 0.30 wide at ±0.25/±0.75/±1.25/±1.75. Pads stack the way stock does, so pad names match `Connector:USB_C_Receptacle_USB2.0_16P` with no remap. The shell is `S1`, the stock symbol's pin number.
- Shell slots S1 at x ±4.32: front drill 0.6x1.7 with copper 2.1 long (y 4.18), rear drill 0.6x1.4 with copper 1.8 long (y 0).
- NPTH Ø0.65 at x ±2.89, y 3.68.
- DERIVED (scaled from the drawing, not dimensioned; approved): shell slot copper width 1.0 mm, and the PCB edge 2.6 mm past the rear-slot centre (line on Dwgs.User). The F.Fab body (8.94 x 7.35) is placed from this derived edge.
- Hole-to-pad clearance is about 0.165 mm (0.185 mm DRC-measured with rounded corners) between the Ø0.65 NPTH and A1/B12, A12/B1. This comes from the vendor layout itself and fails a 0.25 mm hole-clearance rule, so it needs a local rule or exclusion.
- Stock check: the nearest is `Connector_USB:USB_C_Receptacle_GCT_USB4105-xx-A_16P_TopMnt_Horizontal`. It has the same pads, slots and NPTH, but its pads sit 0.01 mm further from the rear slot (4.18-5.33 vs 4.17-5.32), so it is not an exact match and this footprint was built from the Shou Han drawing.
- STEP: none attached. The EasyEDA/LCSC model for C2765186 is named `USB-C-SMD_TYPE-C-6PIN-2MD-073` (a 6-pin part). Its envelope (8.94 wide) looks plausible, but it isn't confirmed to be this 16-pin part.
- Courtyard 0.5 mm. Symbol: stock `Connector:USB_C_Receptacle_USB2.0_16P` (the project's `pdap:USB_C_16P_2MD073` uses merged names like A4B9, so it doesn't fit this footprint). Nothing was added to pdap_ff.kicad_sym.

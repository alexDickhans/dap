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

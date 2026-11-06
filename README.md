# dap

Three boards, each ordered on its own. Open the files in KiCad 10 (these files are generator 10.0). Nothing on the silkscreen is a board name. The plots below are copper, solder mask, and silkscreen from this revision. Where a package body is missing, the drawing is the land pattern.

`main` had an empty I/O board, an empty SoC board, and an older partial DAC. This revision is the placed layouts: I/O and DAC from `alex-audio-board-layout`, SoC from `soc-layout`. Copper was not rerouted except for one duplicated via on the I/O board, called out below.

The I/O connector and the SoC 12-pin connector agree pin for pin. The DAC 30-pin connector and the SoC 30-pin connector agree on pins 1–19, 21–25, and 27–30. They do not agree on pins 20 and 26. See the SoC section before plugging the two boards together.

## I/O board

The schematic title block says "DAP Project IO Board". The board is a 32.25 × 40.00 mm rectangle. It is the ATtiny1616 that reads the click wheel, the hold switch, and the dome buttons, and it passes those signals to the SoC on a 12-pin FFC.

### Pictures

Top copper, top mask, and top silkscreen. Yellow text is the silkscreen. Some references overlap nearby parts. U1 is the QFN land, not a package body. J1 is the vertical 12-pad FFC near the lower left of the connector area.

![I/O board, top copper and silkscreen](docs/images/io-top.png)

Bottom, mirrored so the silkscreen reads as seen from the back. The five rings are the dome-switch lands (SW2 at the center, SW6 toward the top of this view, SW4 toward the bottom, SW5 on the left of this view, SW3 on the right). No dome body is drawn. The two black holes are the unplated mounting holes of SW7.

![I/O board, bottom copper and silkscreen, mirrored](docs/images/io-bottom.png)

The schematic sheet, split so the type stays readable. A few boxes are cut at the tile edge; the KiCad sheet is the complete drawing.

![I/O schematic, J1](docs/images/io-schematic-1.png)

![I/O schematic, ATtiny1616](docs/images/io-schematic-2.png)

![I/O schematic, hold switch](docs/images/io-schematic-3.png)

![I/O schematic, dome buttons](docs/images/io-schematic-4.png)

![I/O schematic, click-wheel serial resistors. The connector symbol is cut off on the left](docs/images/io-schematic-5.png)

![I/O schematic, TPS22917 click-wheel switch](docs/images/io-schematic-6.png)

### Connectors, holes, and test points

Silkscreen prints the reference (J1, J2, SW7, U1) and, for the test points, the value text shown in the top plot (`3v3`, `gnd`, `pa5`, `pa7`, `pb4`, `pb5`). Pin 1 was taken from the placed pad, not from the silkscreen.

| Silk | Part | Where pin 1 is | Connections |
| --- | --- | --- | --- |
| J1 | Hirose FH12-12S-0.5SH, top. The footprint name is the part; the symbol value is `Conn_01x12` and there is no separate manufacturer field. | Upper end of the pad row, toward the top edge of the board. | 1 GND, 2 `updi`, 3 `pwr_5v_en` (drawn with an inversion bar), 4 `wheel_irq`, 5 `gauge_alrt`, 6 `i2c_scl`, 7 GND, 8 `i2c_sda`, 9 GND, 10 `chg_int` (inversion bar), 11 +3V3, 12 GND. |
| J2 | Hirose FH26W-13S-0.3SHW(60), LCSC C424653. That LCSC page is this 13-pin, 0.3 mm, bottom-contact FFC. Top side. | Upper end of the pad row, toward the top edge. | 1 GND, 2 mid, 3 left, 4 up, 5 right, 6 down, 7 no connect, 8 SDI, 9 reset, 10 wake, 11 SDO, 12 clock, 13 `clickwheel_3v3`. |
| SW7 | Slide switch, schematic value `hold`. Top. Two 0.9 mm holes, unplated. | Symbol pin 1 is the pad toward the bottom edge. | Pin 1 `hold_sw`, pin 2 GND, pin 3 open. |
| SW2–SW6 | Dome lands on the bottom. Silkscreen is SW2 MID, SW3 LEFT, SW4 UP, SW5 RIGHT, SW6 DOWN. The footprint has no hole and no 3D body. | Pad 1 is GND, pad 2 is the button. | Same nets as J2 pins 2–6. |
| `3v3`, `gnd`, `pa5`, `pa7`, `pb4`, `pb5` | Round test pads on the top. | — | +3V3, GND, ATtiny PA5, PA7, PB4, PB5. |

### Power and bring-up

+3V3 comes in on J1 pin 11. This board does not regulate it and it has no charger.

U2 is a TPS22917DBV. VIN is +3V3, ON is `wheel_pwr_en` from ATtiny PA4, and VOUT is `clickwheel_3v3` with QOD tied to VOUT. R7, 100k, pulls ON down. CT is open. The wheel stays off until PA4 turns the switch on.

SW7 grounds `hold_sw` when closed. R1, 1M, pulls `hold_sw` up to +3V3. The third throw is open.

DRC against this schematic reports schematic parity clean and 14 missing connections. They were left as drawn. The ones between the FFC and the ATtiny are J1 pins 2, 3, 4, 5, 6, 8, and 10 (`updi`, `pwr_5v_en`, `wheel_irq`, `gauge_alrt`, `i2c_scl`, `i2c_sda`, `chg_int`) to the matching ATtiny pads, plus several GND pads on J1 and the ATtiny exposed pad, `clickwheel_3v3`, `wheel_clk`, and `wheel_sdi`. Do not assume those nets are continuous on the copper. Two I2C vias are also dangling.

### Manufacture

| Setting | Value in this file |
| --- | --- |
| Layers | 4. Outer and inner copper are in the zip. |
| Thickness | 1.6 mm. Copper is 0.035 mm (1 oz) on each copper layer. Dielectric is 0.1 / 1.24 / 0.1 mm FR-4. Mask is 0.01 mm a side. |
| Finish | The stackup says none. Pick the finish when you order. |
| Impedance | Not controlled. Do not order impedance control. |
| Smallest track | 0.2 mm. The net class clearance is 0.2 mm. |
| Smallest via | 0.6 mm pad, 0.3 mm drill, plated. |
| Other holes | SW7, two 0.9 mm holes, unplated, in `io-NPTH.drl`. |
| Copper to outline | 0.32 mm at the closest track. |

One GND via at the SW2 origin was duplicated (same 0.6 / 0.3 mm hole twice). The extra via was deleted. The dome footprint itself has no hole. The plated drill file has one hit there, `X119.0Y-101.0`.

Gerbers are absolute, millimetres, Protel names, solder mask subtracted from silk. Inner 1 is `io-In1_Cu.g1` and inner 2 is `io-In2_Cu.g2`. The zip has no job file and no drill map. KiCad's drill Y is negative; `production/io/io-pos.csv` uses those same numbers. Do not flip Y, and do not negate bottom X. Bottom rotation is KiCad's. Look at the assembly preview before paying. The parts that are easy to rotate wrong are J1, J2, U1, U2, SW7, and the five domes on the bottom.

Files: `production/io/io-gerbers.zip`, `production/io/io-bom.csv`, `production/io/io-pos.csv`. The board is `hardware/io/io.kicad_pcb`, the schematic is `hardware/io/io.kicad_sch`.

The BOM comment is the schematic value. Passives have no voltage, tolerance, or manufacturer field on the symbol, so none was added. Nothing on this board is marked do-not-populate.

## DAC board

70.612 × 73.752 mm rectangle. No board name on the silk. Every part is on the top. The bottom plot is copper and the jack holes only.

This board is the ES9038Q2M, the analog filters, the gain switch, the mute, and the headphone jack. It does not make its own analog rails and it has no charger.

### Pictures

Top copper and silkscreen. Reference text overlaps in the dense areas. The jack is the outline on the left.

![DAC board, top copper and silkscreen](docs/images/dac-top.png)

Bottom, mirrored. No components. The cyan ovals are the jack holes seen from the back.

![DAC board, bottom copper, mirrored](docs/images/dac-bottom.png)

![DAC connector, pins 15–30, and the +3V3/+3V3A and +5V/+5VA ties](docs/images/dac-connector-1.png)

![DAC connector, crossed-out simulation sources](docs/images/dac-connector-2.png)

![DAC connector, pins 1–14](docs/images/dac-connector-3.png)

![DAC connector test points](docs/images/dac-connector-4.png)

![DAC clock LDO. SYS feeds U13 through FB2, and EN is tied to IN](docs/images/dac-clock-1.png)

![ES9038Q2M digital side. The symbol is cut off on the right](docs/images/dac-ess-1.png)

![Headphone jack SJ1-3515N. The rest of the mute sheet is cut off on the left](docs/images/dac-jacks-2.png)

![Fault latch U11. Both comparator outputs land on the same clear net](docs/images/dac-enable-1.png)

![Mute gate. R52 is not fitted. R53, 0 ohm, is fitted](docs/images/dac-enable-2.png)

### Connectors, holes, and test points

| Silk | Part | Where pin 1 is | Connections |
| --- | --- | --- | --- |
| J2 | Hirose FH12-30S-0.5SH, top. Symbol value `Conn_01x30`. | Upper end of the pad row, toward the top edge. | 1 GND, 2 `i2s.sd`, 3 GND, 4 `i2s.ws`, 5 GND, 6 `i2s.bclk`, 7 GND, 8 `i2c.scl`, 9 GND, 10 `i2c.sda`, 11 GND, 12 `clk_en`, 13 `sel_mid`, 14 `sel_iem`, 15 `dac_en` (inversion bar), 16 `hp_en`, 17 `gpio_fault_clr`, 18 `plug_det`, 19 `gpio_mute` (inversion bar), 20 +5V, 21 +12VA, 22 +12VA, 23 −12VA, 24 −12VA, 25 GND, 26 +3V3, 27 +4V5A, 28 −4V5A, 29 SYS, 30 GND. |
| J1 | CUI SJ1-3515N, top. Plated oval holes. | Pin 1, the sleeve, is the leftmost pad, at the footprint origin. | 1 sleeve GND, 2 tip, 3 ring, 4 tip switch, 5 ring switch open. |
| TP11 | Silk reads `+5VA`. | — | That pad is on the net named +5V. On this board +5V and +5VA are the same copper, and +3V3 and +3V3A are the same copper. |
| Other round pads | Silk is the value: `GND`, `SYS`, `+4V5A`, `-4V5A`, `+3V3`, `+12VA`, `-12VA`, `PG1`, `PG2`, `SDA`, `SCL`, `BCLK`, `WS`, `SD`, `MUTE`, `DAC_EN`, `CLK_EN`, `RAW+`, `RAW-`, `V+`, `V-`, `GAIN_L`, `GAIN_R`, `MOS_MUTE`, `DC_PROT_IN`, `SHIFT_STAT`. | — | The silk text is the net, except TP11 as noted above. `DC_PROT_IN` is on both TP31 and TP32. |

### Power and bring-up

Every supply named above arrives on J2. There is no regulator for those rails on this board.

U13 is an LP5907SNX-3.3. Its input is SYS through FB2, and its enable pin is tied to that same input. Its output feeds the oscillator. The oscillator output enable is `clk_en` from J2 pin 12.

U8 is an ES9312Q. Its `CHIP_EN` pin is pulled to +5V by R37, 47k. It is not driven by `dac_en`. `dac_en` goes to the ES9038Q2M reset pin.

U6 is an OPA1622. Its enable pin is `hp_en` from J2 pin 16.

U12 is an SN74LVC1G11. Its inputs are the fault latch output, `hp_en`, and `gpio_mute`. The output goes through R53, a fitted 0 ohm, to the mute net that drives Q1. Q1 is drawn as `Q_NMOS_DGS` with no manufacturer part. Its drain is the photo-MOS LED pin, its source is GND. R52 is a 0 ohm marked do-not-populate, between `gpio_mute` and that mute net. Leave R52 off.

U11 is an SN74LVC1G74. D and preset are tied to +3V3. Clock is `gpio_fault_clr`. Clear is the net both TLV6700 outputs share (`comp_l` and `comp_r` are the same copper). Q is the `SHIFT_STAT` test point and the A input of U12.

U4 is an ADG1412. Its VSS pin is the −12VA rail, not ground. The ERC note that VSS is not a ground pin is that connection.

Left off on purpose, and absent from the BOM: V1–V6 (crossed-out simulation sources; V3–V6 have no footprint), I1, and R52. `hardware/dac/ldo.kicad_sch` is not in the sheet hierarchy, so the TPS7A2033 on that sheet is not on this board.

DRC reports 0 unconnected pads and schematic parity limited to the four missing simulation-source footprints. Silk overlaps the copper in many places. That was left as drawn.

Ferrite beads FB1 and FB2 are beads on 0603 chip lands (`L_0603` in the footprint name). They are not wound inductors.

### Manufacture

| Setting | Value in this file |
| --- | --- |
| Layers | 4. |
| Thickness | 1.6 mm. Copper 0.035 mm on each copper layer. Dielectric 0.1 / 1.24 / 0.1 mm FR-4. Mask 0.01 mm a side. |
| Finish | Not specified. |
| Impedance | Not controlled. |
| Smallest track | 0.15 mm. Net class clearance is 0.2 mm. |
| Smallest via | 0.6 mm pad, 0.3 mm drill, plated. |
| Other holes | The jack holes are plated. The unplated drill file was empty and is not in the zip. |
| Copper to outline | 0.95 mm at the closest via. |

Same gerber rules as the I/O board. Inner layers are `dac-In1_Cu.g1` and `dac-In2_Cu.g2`. Position Y matches the drill file and is negative. Check the preview. Easy to rotate wrong: J1, J2, U1, U4, U6, U8, U13, X1, and Q1. There are no bottom parts.

Files: `production/dac/dac-gerbers.zip`, `production/dac/dac-bom.csv`, `production/dac/dac-pos.csv`. Design files are `hardware/dac/dac.kicad_pcb` and `hardware/dac/dac.kicad_sch`.

## SoC board

82 × 94 mm, corners rounded at 4.5 mm. No board name on the silk. The placed parts are inside that outline, including the display FPC, the microSD socket, the backlight, and the ±12 V circuit. Four mounting holes sit on the corner radii. Their reference is `REF**`, they are not on the schematic, and the parity check reports them as extra footprints. Leave them.

The stackup stored in the file is not a board you can order. Each of the four copper layers is set to 1.6 mm, so the file's total thickness is 7.86 mm. Order a normal 1.6 mm, 4-layer, 1 oz (0.035 mm) board. The gerbers do not carry copper weight. Do not "correct" the KiCad stackup to hide this; it was left as stored.

### Pictures

Top copper and silkscreen. DS1 on the left is the 40-pin FPC land, not the display module. J1 at the bottom edge is the USB-C land, not a connector body. The large rings are plated holes (the module and the M3 corners), not components. J3 at the upper right is the microSD land; the two black dots are its unplated locating holes.

![SoC board, top copper and silkscreen](docs/images/soc-top.png)

Bottom, mirrored. The clustered labels are the back test points. The silkscreen overlaps itself. The corner rings are the M3 holes.

![SoC board, bottom copper and silkscreen, mirrored](docs/images/soc-bottom.png)

![SoC J5, the 12-pin connector to the I/O board](docs/images/soc-io-connector.png)

![SoC J4, the 30-pin connector to the DAC. Pin 20 goes through FB6 to +5V. Pin 26 is +3V3A](docs/images/soc-dac-connector.png)

![SoC USB-C. Both plug orientations are wired. CC1 and CC2 each have 5.1k to GND](docs/images/soc-usb-1.png)

![SoC USB data after the common-mode choke, and the VBUS divider](docs/images/soc-usb-2.png)

![Battery connector, 7 A fuse, 10k NTC, and DW01A](docs/images/soc-battery-1.png)

![TPS61088 5 V boost. R12, the MODE pulldown, is not fitted](docs/images/soc-5v-1.png)

![TPS62840. EN is tied to SYS. MODE is tied to GND](docs/images/soc-5v-2.png)

![TPS7A20. The voltage-option digits are still xxx. EN is tied to IN](docs/images/soc-analog-1.png)

![LM27762. Both enable pins are tied to +5V. Outputs are +4V5A and −4V5A](docs/images/soc-analog-2.png)

![TPS65131 and Q3, value A03401A. ENP and ENN are hp_en](docs/images/soc-hv-1.png)

### Connectors, holes, and test points

| Silk | Part | Where pin 1 is | Connections |
| --- | --- | --- | --- |
| J5 | Hirose FH12-12S-0.5SH, top. | End toward the top edge. | Same order as I/O J1: 1 GND, 2 `input_updi`, 3 `5v_en`, 4 `input_irq`, 5 `fuel_gauge_alert`, 6 I2C SCL, 7 GND, 8 I2C SDA, 9 GND, 10 `chg_int`, 11 +3V3, 12 GND. |
| J4 | Hirose FH12-30S-0.5SH, top. | Right-hand end of the pad row. | Pins 1–19 match the DAC J2 names. Pin 20 is one side of FB6; the other side of FB6 is +5V. Pins 21–22 +12VA, 23–24 −12VA, 25 GND, 26 +3V3A (the U9 output, not the digital +3V3), 27 +4V5A, 28 −4V5A, 29 SYS, 30 GND. |
| J1 | SHOU HAN TYPE-C 16PIN 2MD(073), LCSC C2765186. That page is this 16-pin, right-angle, surface-mount receptacle. Top. Two 0.65 mm unplated holes. | A1 is the left ground pad, toward the top of the connector relative to its center. The opening faces the bottom edge. | A6 and B6 are both D+. A7 and B7 are both D−. VBUS is A4, A9, B4, and B9. CC1 and CC2 are separate nets, each pulled to GND by 5.1k (R1, R2). SBU1 and SBU2 are open. This is not a single-orientation socket. |
| J3 | MicroSD, value `TF-CARD H1.8`, top, rotation 180. Two 1.0 mm unplated holes. | Left end of the pad row. | DAT2, CD/DAT3, CMD, VDD (`VCC_SD`), CLK, VSS, DAT0, DAT1, and a card-detect pin. |
| BT1 | JST S2B-XH-A(LF)(SN), LCSC C157931. That page is this 2-pin, 2.5 mm, right-angle header. The footprint is that header. Top, rotation 90. | Symbol pin 1 is the lower of the two pins (farther from the top edge). | Pin 1 is +, pin 2 is −BATT. The cell is not on the board. |
| `REF**` | Four M3 holes, 3.2 mm, plated, with 0.5 mm vias in the pad. | — | At the four corner-arc centers. |
| Front test silk | `+BATT`, `+5V`, `+3V3`, `SDA`, `SCL` | — | Those nets. SDA and SCL are the power I2C. |
| Back test silk | `VBUS`, `SYS`, `+3V0`, `+3V3A`, `+4V5A`, `+12VA`, `-4V5A`, `-12VA`, `GND` | — | Those nets. The labels overlap. |

A cable between DAC J2 and SoC J4 ties DAC pin 20 (+5V, no bead on the DAC) to SoC FB6, and ties DAC pin 26 (+3V3, which is also +3V3A on the DAC) to the SoC's analog 3.3 V LDO output. The other shared pins match.

### Power and bring-up

USB VBUS feeds the BQ25601 (U4). There is a charger. `~QON` is tied to GND. `~CE` is open on the schematic, and the PCB shorts pad 9 to a GND track. That short was left in place. Do not read it as an intentional schematic connection.

BT1 pin 1 goes through F1, value `7A Fuse`, 1206, no manufacturer part, to `+BATT`. TH1 is a 10k NTC on an 0402 resistor land, between the charger thermistor pin and −BATT. U3 is a DW01A. Q1 and Q2 are both AO8814.

U5 is a TPS61088RHLR. Its enable pin is `5v_en` from J5 pin 3, which is the I/O `pwr_5v_en` net. The input is SYS through FB1. R12 is 0 ohm, marked do-not-populate, from MODE to GND. Leave it off; MODE is otherwise open. The 5 V output feeds the module's +5V_INPUT pins, U10, and FB5.

U6 is a TPS62840DLCR. VIN and EN are both SYS, so it runs whenever SYS is up. MODE is tied to GND. STOP is open. VSET is R19, 267k, to GND. The output net is named +3V3. U7 is an ME6211C30M5, also enabled from SYS, and its output net is named +3V0.

U9 is a TPS7A20xxxDQN. The `xxx` is what the symbol says; the voltage option was not filled in. IN and EN are tied, and that node is +5V through FB5. The output net is +3V3A. FB5's LCSC field is C1002. That product page did not resolve, so do not order FB5 from C1002 until you can open the part. FB5 is a ferrite bead on a 0603 chip land.

U10 is an LM27762. VIN, EN+, and EN− are +5V, so the ±4.5 V rails come up with the 5 V boost rather than with `hp_en`. OUT+ is +4V5A and OUT− is −4V5A. PGOOD is open.

U8 is a TPS65131RGE. ENP and ENN are `hp_en`. FB4 sits between the VPOS net and +12VA. FB3 sits between the VNEG net and −12VA. Q3's value is A03401A. Its datasheet property points at a Si2323DS PDF. Those are not the same orderable number. The BOM says A03401A.

DS1's value is NHD-3.5-640480EF-MSXP and the footprint is the Hirose FH12A-40S land. IM1 is tied to +3V0, IM0 to GND, LANSEL to GND, T_IM to GND. DSI D2 and D3 are tied to GND. The backlight driver is U11, a TPS61160, enabled from SYS, with its control pin on the module PWM net.

D2 is an RCLAMP0522P-ES on the connector side of the USB pair. Its no-connect pads are shorted to the D+ and D− tracks. That was left as drawn.

Left off on purpose: R12 only. `hardware/soc/3v3_power.kicad_sch` is not in the sheet hierarchy.

DRC reports 322 unconnected items, including the backlight path and many +3V3 and GND pads. Schematic parity is the four mounting holes. This layout is not fully routed. Silk overlaps, the USB no-connect pads are shorted, U4 pad 9 is shorted to GND copper, and the USB ground pads are 0.185 mm from the unplated holes against a 0.25 mm rule. None of that was moved.

These symbols have no manufacturer part: D1 (`TVS`), D3–D8 (`D_TVS`), D9–D11 (`D_Schottky`), F1 (`7A Fuse`). The BOM does not invent one.

### Manufacture

| Setting | What to order |
| --- | --- |
| Layers | 4. |
| Thickness | Order 1.6 mm and 1 oz copper. The file says 1.6 mm of copper on every layer and 7.86 mm overall. That number is not real. |
| Finish | Not specified. |
| Impedance | The design rules have USB and DSI pair widths. `dielectric_constraints` is off, and the stored stackup is not an impedance stack. Do not order impedance control. |
| Smallest track | 0.165 mm, on the USB pair. |
| Smallest via | 0.4 mm pad, 0.2 mm drill, plated. These are the thermal vias as well as signal vias. |
| Plated holes | M3 at 3.2 mm, the module holes at 2.6 mm, the JST pins at 1.0 mm, the USB shield ovals, and the thermal vias. |
| Unplated holes | USB-C, 0.65 mm, and microSD, 1.0 mm, in `soc-NPTH.drl`. |
| Copper to outline | 0.40 mm at the closest track on a straight edge. |

Same gerber rules. Inner layers are `soc-In1_Cu.g1` and `soc-In2_Cu.g2`. Position Y matches the drill file. Check the preview. Easy to rotate wrong: J1, J3, J4, J5, BT1, U1, U4, U8, U9, U10, Q1, Q2, Q3, D9, D10, D11, and every test point on the bottom.

Files: `production/soc/soc-gerbers.zip`, `production/soc/soc-bom.csv`, `production/soc/soc-pos.csv`. Design files are `hardware/soc/soc.kicad_pcb` and `hardware/soc/soc.kicad_sch`.

# 14 Sauna logger PCB

[← Hot tub logger case](13-hot-tub-logger-case.md) · [README](../README.md) · [Next: Logger carrier PCB →](15-logger-carrier-pcb.md)

Design record for the printed circuit board that replaces the sauna logger's perfboard carrier and MAX31865 breakout ([decision 27](10-design-decisions.md)). Work done 2026-11-09.

> **Status: superseded before ordering** by the [one-design 60 × 40 board](15-logger-carrier-pcb.md) ([decision 28](10-design-decisions.md)). Kept because the circuit reasoning below still applies to it.

![Sauna carrier PCB, 3D render](../hardware/pcb/sauna-carrier/fab/sauna-carrier-iso.png)

## Files

All in [`hardware/pcb/sauna-carrier/`](../hardware/pcb/sauna-carrier/).

| File | Content |
| --- | --- |
| `make_pcb.py` | The source. Parts, nets, placement and routing; writes the KiCad project |
| `make_fab.py` | Runs every check, then writes `fab/` |
| `sauna-carrier.kicad_sch`, `.kicad_pcb`, `.kicad_pro` | The KiCad project. Generated, so edit `make_pcb.py` |
| `fab/sauna-carrier-gerbers.zip` | Upload this to JLCPCB |
| `fab/sauna-carrier-bom.csv`, `-cpl.csv` | JLCPCB assembly files: parts list and placement |
| `fab/sauna-carrier-schematic.pdf`, `-print-1to1.pdf`, `-top.png`, `-bottom.png`, `-iso.png` | For review. Print the 1:1 PDF at actual size |
| `fab/checks/` | ERC and DRC reports, and the netlist the independent check reads |

## What changed from the perfboard

| Item | Perfboard | PCB |
| --- | --- | --- |
| RTD front end | Purple MAX31865 breakout, overhanging the board by 21 mm | MAX31865 on the board |
| 3-wire setting | Solder jumpers, and one trace to cut | Wired for 3-wire. Nothing to set |
| M8 cable | Screw terminals on the breakout | 3-way 3.5 mm screw terminal on the board: the same cable moves across |
| Panel USB-C | Soldered to the carrier, no protection | 2-way 3.5 mm screw terminal, through a Schottky diode |
| Button | 2-way JST-XH | The same, so the same plug fits |
| Outline, corner holes, sockets | 70 × 30, four M2 holes | Identical positions |

The outline stays 70 × 30 on purpose. Shrinking to the Heltec's length would save only about 7 mm and would rule out the printed case. Removing the breakout's overhang is what frees the space, and a smaller case can use that later with this board.

## Circuit

From the MAX31865 datasheet (rev 3, 3-wire application circuit, page 24), checked against a third-party copy of the PDF because analog.com timed out.

| Ref | Part | Why |
| --- | --- | --- |
| U1 | MAX31865ATP+T, TQFN-20 | SPI pins unchanged: CS 4, SDI 5, SDO 2, SCK 6 |
| R1 | 430 Ω 0.1% 25 ppm/°C, 0805 | Sets the scale. Matches `RREF = 430.0` in the firmware |
| C1, C2 | 100 nF | VDD and DVDD bypass, as the datasheet asks |
| C3 | 100 nF | Filter across RTDIN, the datasheet's value for a 100 Ω RTD. The driver's 10 ms bias wait is well over the 1.6 ms it needs |
| R5 | 10 MΩ, RTDIN+ to BIAS | Datasheet page 21: a broken RTD+ lead then reads full scale. The firmware reports that as a wrong sensor, instead of showing a plausible false temperature. Adds about 0.02 °C |
| R2, R3, R4 | 1 kΩ on SDI, SCLK, CS | The chip's pins must not exceed DVDD + 0.3 V. The GPIOs stay driven briefly after Vext switches off, and these limit that current |
| D1 | SS34 Schottky, panel USB-C to the 5 V pin | Blocks reversed leads, and stops the on-board USB-C feeding the panel socket. Costs about 0.4 V while charging |

Left out on purpose: a bulk capacitor on Vext. Charging 10 µF from a rail that also feeds the ESP32 could pull 3.3 V down enough to cause a brownout each time Vext switches on.

Still applies: charge from one USB-C socket at a time. D1 reduces the risk but the Heltec's datasheet asks for one source only.

## Layout

Two layers, 1.6 mm, all parts on top, ground pour on both faces. Every signal is on the top layer, so the underside stays solid ground.

- **R1 is Kelvin-connected.** BIAS and REFIN+ reach its pad on separate tracks, as do REFIN− and ISENSOR, so track resistance does not enter the reference.
- **F+ and RTD− have matched resistance.** 3-wire mode assumes the two current-carrying paths are equal. RTD− is longer, so it is wider: 0.45 mm against 0.25 mm, about 45 squares each.
- **Two tracks pass between resistor pads** (F+ under R5, SCLK under R2). That avoids vias and keeps the ground plane whole.
- **U1's exposed pad** reaches ground through pins 10, 15 and 16, with no vias in the pad.

## Checks

`make_fab.py` stops at the first failure.

| Check | Result (2026-11-09) |
| --- | --- |
| KiCad ERC | 0 violations |
| KiCad DRC, with JLCPCB 2-layer limits | 0 violations, 0 unconnected |
| Schematic against board | 0 mismatches |
| Independent net check: finished board against the datasheet, `sensor_max31865.cpp`, `main.cpp` and [02 Wiring](02-wiring.md) | Pass. Tried with 7 injected faults (swapped signals, untied pins, reversed diode); all caught |
| Socket positions against the Heltec | Asserted in `make_pcb.py`: 2.54 pitch, rows 22.86 apart, same places as `parts.scad` |
| Gerbers read back | Outline 70 × 30. Holes: 38 × 1.0, 5 × 1.2, 22 × 0.3, 4 × 2.2 NPTH |

Not checked: a 3D clash test in `case.scad`. The outline, holes and sockets match, and everything added is shorter than the Heltec stack. The two breakout posts go unused.

## Parts

JLCPCB fits the ten surface-mount parts from `fab/sauna-carrier-bom.csv`. LCSC numbers are in that file. U1 (C118474) and R1 (C865488) are Extended parts; the rest are Basic.

Solder these by hand:

| Ref | Part |
| --- | --- |
| J2, J3 | 1 × 18 female socket, 2.54 mm, 8.5 mm tall (as on the perfboard) |
| J1 | 3-way PCB screw terminal, 3.5 mm pitch, wires entering from the side |
| J5 | 2-way PCB screw terminal, 3.5 mm pitch |
| J4 | JST-XH 2-way top entry, B2B-XH-A |

## Ordering

1. At [jlcpcb.com](https://jlcpcb.com), upload `fab/sauna-carrier-gerbers.zip`. Choose 2 layers, 1.6 mm, ENIG (the box lives in damp air), and "Specify a location" for the order number: it goes where `JLCJLCJLCJLC` is printed on the underside.
2. Turn on PCB Assembly: **Economic**, top side, assemble 2 of the 5 boards. Upload the BOM and CPL files. About two-thirds of the assembly price is fixed per order (setup, stencil, loading fees), and Standard's fixed fees are about three times Economic's.
3. In the placement preview, check U1's pin-1 dot against the dot on the board, and D1's stripe against the stripe outline. JLCPCB's parts can be stored at a different rotation from KiCad's, so correct any that are turned. U1's pink pin-1 dot must be at the top of its left-hand side, beside the white triangle. On the first upload (2026-11-09) it came in a quarter turn out; `make_fab.py` now allows for that, but check it every time.

## First-board tests

1. Before fitting the Heltec: meter Ve to GND and 5 V to GND for shorts.
2. Plug in the Heltec and run [`rtd_test`](../firmware/tools/rtd_test/) with the PT100 connected.
3. Compare with the thermometer, as in [08 Build guide](08-build-guide.md).
4. Charge through the panel USB-C and confirm the LiPo voltage rises: this is the first test of D1's voltage drop.
5. Undo the RTD+ (yellow) wire and confirm a fault or "wrong sensor", which proves R5.

## Regenerating

```
K=/Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/Current/bin/python3
$K -B hardware/pcb/sauna-carrier/make_pcb.py
$K -B hardware/pcb/sauna-carrier/make_fab.py
```

Opening the project in KiCad and looking around is safe. Changes saved there are lost the next time `make_pcb.py` runs.

# 15 Logger carrier PCB

[← Sauna logger PCB](14-sauna-carrier-pcb.md) · [README](../README.md) · [Next: Portable display case →](16-portable-display-case.md)

Design record for the one printed board that serves the sauna logger, the hot tub logger and the portable display ([decision 28](10-design-decisions.md)). Since [decision 29](10-design-decisions.md) the display has no carrier, so the board serves the two loggers. Work done 2026-11-09. The circuit reasoning is in [14](14-sauna-carrier-pcb.md) and still applies; this page covers what is different.

> **Status:** designed and checked in KiCad 10.0.3. Not ordered, not built, not tested on hardware. The firmware needs no change. The cases still need redrawing for this board.

![Logger carrier PCB, 3D render](../hardware/pcb/logger-carrier/fab/logger-carrier-iso.png)

## What to fit

The parts fitted decide what the board does.

| Unit | JLCPCB fits | You solder |
| --- | --- | --- |
| Sauna logger | U1, R1–R5, C1–C3, D1 | J1, J2, J3, J4, J5 |
| Hot tub logger | Nothing | D1, R6, J6, J2, J3, J4, J5 |
| Portable display | Not used | No carrier since [decision 29](10-design-decisions.md): the bare Heltec is clamped into the case lid. A spare board could still take J2, J3 and J4 |

**Never fit R6 or J6 on a board that has R2.** GPIO 5 is SDI on the sauna logger and DQ on the hot tub logger.

| Ref | Part |
| --- | --- |
| J1 | 3-way PCB screw terminal, 3.5 mm pitch, wires entering from the side |
| J5 | 2-way PCB screw terminal, 3.5 mm pitch |
| J2, J3 | 1 × 18 female socket, 2.54 mm, 8.5 mm tall |
| J4 | JST-XH 2-way top entry, B2B-XH-A |
| J6 | JST-XH 3-way top entry, B3B-XH-A. Pins DQ, GND, VDD, marked on the board |
| R6 | 4.7 kΩ axial, 7.62 mm between holes |
| D1 | SS34 Schottky, SMA package. Large enough to solder by hand |

J6's pin order is the as-built hot tub order. A ready-made plug may not match, so wire by function.

## What changed from the 30 × 70 design

| Item | 30 × 70 | This board |
| --- | --- | --- |
| Outline | 70 × 30 | 60 × 40, the size of the hot tub and display perfboards |
| Corner holes | 66.4 × 25.6 centres | 56.2 × 36.4 centres, as in `case.scad`'s hot tub model |
| Sockets | Rows 22.86 apart | The same spacing, at the positions of the 40 × 60 perfboard |
| U1 and its small parts | Beside the Heltec | Under the Heltec, which leaves about 11 mm of clearance |
| Connectors | Left-hand end | Along the long edge below the Heltec; wires leave that edge |
| F+ and RTD− tracks | Matched by width | Same width and about the same length (26 mm) |
| Added | | J6 and R6, for the DS18B20 |

## Checks

`make_fab.py` stops at the first failure.

| Check | Result (2026-11-09) |
| --- | --- |
| KiCad ERC | 0 violations |
| KiCad DRC, with JLCPCB 2-layer limits | 0 violations, 0 unconnected |
| Schematic against board | 0 mismatches |
| Independent net check: finished board against the datasheet, both sensor drivers, `main.cpp` and [02 Wiring](02-wiring.md) | Pass. Tried with 8 injected faults, including three on the DS18B20 wiring; all caught |
| Gerbers read back | Outline 60 × 40. Holes: 38 × 1.0, 3 × 0.95, 2 × 0.8, 5 × 1.2, 24 × 0.3, 4 × 2.2 NPTH |

None of these can see JLCPCB's parts library, which is why the placement preview matters.

## Ordering

Files are in [`hardware/pcb/logger-carrier/fab/`](../hardware/pcb/logger-carrier/fab/).

1. At [jlcpcb.com](https://jlcpcb.com), upload `logger-carrier-gerbers.zip`. Check it detects 40 × 60 mm and that Dimensions matches. Choose Single PCB, 1.6 mm, green, ENIG, quantity 5. OSP blocks Economic assembly.
2. Turn on PCB Assembly: Economic, top side, assemble 2 of the 5 boards. Upload `logger-carrier-bom.csv` and `logger-carrier-cpl.csv`.
3. In the placement preview, with the connectors along the bottom edge: U1's pink pin-1 dot must be at the right-hand end of its top edge, beside the white triangle. D1's stripe must be at its left-hand end. `make_fab.py` subtracts 90° from U1's rotation because of what the first preview showed, but this exact rotation has not been seen in a preview.

## First-board tests

As in [14](14-sauna-carrier-pcb.md#first-board-tests) for the sauna logger. For the hot tub logger, run [`hottub_wiring_test`](../firmware/tools/hottub_wiring_test/) first, with no sensor problems expected on the shared GPIO 5, because R2 is not fitted.

## Open items

| Item | Notes |
| --- | --- |
| Cases | Both logger cases need redrawing for this board. Posts at 56.2 × 36.4 centres, M2. Screw terminals stand about 10 mm tall and take wires from the long edge. |
| Corner-hole spacing | Comes from the hot tub case model, itself from a photo. It no longer needs to match the perfboard, because the new cases will follow this board |

## Regenerating

```
K=/Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/Current/bin/python3
$K -B hardware/pcb/logger-carrier/make_pcb.py
$K -B hardware/pcb/logger-carrier/make_fab.py
```

Changes saved in KiCad are lost the next time `make_pcb.py` runs.

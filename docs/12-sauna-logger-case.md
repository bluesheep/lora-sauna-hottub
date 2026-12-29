# 12 Sauna logger case

[← Perfboard layouts](11-perfboard-layouts.md) · [README](../README.md) · [Next: Hot tub logger case →](13-hot-tub-logger-case.md)

Design record for the printed sauna logger case: what was measured, what was built, why, and what is still open. Work done 2026-10-25 and 2026-10-26. Requirements are in [07 Enclosures](07-enclosures.md); print settings and the hardware list are in the [enclosures README](../hardware/enclosures/README.md).

> **Status:** body printed once; the faults it showed are fixed in the model, but the body has not been reprinted with all the fixes.

![Sauna logger case: front, side, back, iso, section and underside](img/case-views.png)

## Files

All in [`hardware/enclosures/`](../hardware/enclosures/).

| File | Content |
| --- | --- |
| [`parts.scad`](../hardware/enclosures/parts.scad) | Reference models of the parts inside, for sizing and clash checks. Not printable |
| [`case.scad`](../hardware/enclosures/case.scad) | Body, lid, bracket, gasket, antenna washer. Includes `parts.scad` |
| [`make_views.py`](../hardware/enclosures/make_views.py) | Renders the four images in `docs/img/` |
| `logger-body.stl`, `logger-lid.stl`, `bracket.stl` | ASA parts, in print orientation |
| `logger-gasket.stl`, `antenna-washer.stl` | TPU 95A parts, in print orientation |

## As-built record (bench photos, 2026-10-25)

Taken from photos of the sauna logger bench build taken apart. Where this differs from earlier docs, the as-built wins.

| Item | As built | Earlier assumption |
| --- | --- | --- |
| M8 cable cores | Red, yellow, black | Red, red, blue |
| MAX31865 terminals | F+ red, RTD+ yellow, RTD− black, F− empty | — |
| M8 pin per core | Not yet confirmed | Reds on pins 1 and 4, blue on 3 |
| LiPo | 102540, 1100 mAh, 4.07 Wh (about 10 × 25 × 40 mm). Power budget keeps 1000 mAh | 1000 mAh |
| Antenna | External black whip on SMA, via a U.FL pigtail | Stock antenna inside |
| Button socket | JST-XH, confirmed | JST-XH |
| Breakout header | Perfboard column **B** (found later, from a misaligned post) | Column A, as drawn in [11](11-perfboard-layouts.md) |
| Board stack | Each board on a 2.54 mm pin spacer above an 8.5 mm socket or header | Datasheet 10.2 mm stacked on top of the sockets |

## Part sizes and sources

Models in [`parts.scad`](../hardware/enclosures/parts.scad). Sizes marked EST there are estimates: measure the part before relying on them.

![Part models: top, front, side, iso](img/parts-views.png)

| Part | Key sizes (mm) | Source |
| --- | --- | --- |
| Carrier perfboard | 70 × 30 × 1.6; holes A–X × 01–10 at 2.54. Corner mounting holes 1.8 from the ends, 2.2 from the long edges | Board on hand; thickness EST; corner holes from a photo against the hole grid |
| Heltec WiFi LoRa 32 V3.2 | Board 50.2 × 25.5. Two 1 × 18 headers, 17 × 2.54 end pin to end pin, 22.86 apart | Datasheet |
| Heltec OLED module | 33.28 × 18.56 × 5; far edge 48.1 from the USB-C end | Datasheet |
| Heltec stack | 8.5 socket + 2.54 pin spacer + 1.6 board + 5 OLED: OLED top about 17.5 above the carrier | Side photo. The datasheet's 10.2 is the board's own thickness, not extra height |
| Heltec USB-C | Receptacle 8.94 × 3.26; plug overmould up to 12.35 × 6.5 | USB-C standard |
| MAX31865 breakout (purple clone) | 24 along the header × 28 header edge to terminal edge; 1.6 thick; stands on an 8.5 header plus 2.54 spacer | 28 confirmed with calipers; header height EST |
| Breakout terminals | Two 2-way blocks, 3.5 pitch; each 7 wide × 7 deep × 8.5 tall | Pitch from photo; sizes by ruler |
| JST-XH 2-pin vertical | 5.0 × 5.75 × 7, 2.5 pitch | Standard part size |
| Button, 16 mm metal momentary | Thread 16; nut 19 AF / 21.7 AC, 3 thick (EST); cap 11.6, 3.7 proud; 23.5 overall including the screw lugs, so about 20 behind the panel | Supplier drawing; lugs confirmed by owner |
| LiPo 102540 | 10 × 25 × 40 | Label |
| Whip antenna | Body 9 × 52; SMA stack 18 (hex about 8.6 across); about 70 overall | Ruler photo, ±1 |
| SMA bulkhead | Thread 6.5, 11 long, 6.2 free once the aerial is on; nut 1.8 | Measured by owner |
| Panel USB-C (charge only) | Flange 19 × 5.2 × 2; M2 holes at 14.5 centres; shell about 10.6 wide, 9.5 deep (11.5 to the tail ends); wires 56 | Supplier drawing. Hole spacing first misread as 19 (the flange length) |
| M8 cable | 4 outside diameter, hardwired, through a hole ([decision 18](10-design-decisions.md)) | Owner |

## Case design

### Layout

Landscape. The owner prefers it, and the firmware draws 128 × 64 landscape screens; portrait would leave the screen 64 px wide.

| Face | What is there |
| --- | --- |
| Front (lid) | OLED window upper left, button lower right, "SAUNA" engraved under the window, level with the button |
| Roof | Antenna bulkhead, centred |
| Underside | M8 cable (right), panel USB-C (middle), breather vent (left) |
| Back | Wall-mount pocket, hidden when hung |

Inside, seen from the front: the carrier lies along the wall in the upper row, breakout on the right above the cable entry, Heltec USB-C end towards the left wall. Lower row: LiPo on the left, button on the right, panel USB-C in the floor between them.

![Inside the case: parts in place, and the mounting points](img/case-layout.png)

### Size

Outside: **122 wide × 76 high (at the wall) × 40 deep**. The roof falls 15° away from the wall, so the front is about 65 high. The antenna boss stands 1 mm above the roof (77 at the wall).

| Step | Outside W × H × D | Why it changed |
| --- | --- | --- |
| First draft | 122 × 71 × 36 | — |
| Taller | 122 × 75 × 36 | The Heltec must pass under the sealing rim when it is plugged in |
| Current | 122 × 76 × 40 | Room for the wall-mount pocket behind the parts |

The rim check is now an `assert` in `case.scad`: the build stops if the Heltec's top edge comes within 1 mm of the rim. Current clearance is about 1.3 mm.

| Direction | Inside allocation (mm) |
| --- | --- |
| Width, 116 | Cable bend space 15, breakout and carrier 91.2, margin 9.8 |
| Height | Lower row 27, carrier 30, headroom to the rim |
| Depth, 34 (back wall to lid) | Carrier 8 off the back wall (4 for the mount pocket's backing, 4 for solder tails), then the board stack |

### Shell and styling

| Feature | Size (mm) |
| --- | --- |
| Walls, lid | 3, 3 |
| Edge radius | 5 outside; 2 inside, so the wall stays 3 |
| Shadow line at the lid seam | 0.7 |
| Rim frame | 7 wide at the opening; carries the groove |
| Seal groove | 2.2 wide × 1.5 deep, centre 4.2 in from the outside |
| Lid bolts | Countersunk, 6.8 head, 3.4 clearance |
| OLED window | 25 × 14 opening, 1.2 chamfered bezel; 31 × 19.6 × 1 pane in a 36 × 26 pad that reaches to 1 mm above the OLED. Bonded with UV resin, which worked well (owner, 2026-11-04) |
| Button | 16.4 hole in the lid; engraved ring 24.8–25.6 dia, 0.4 deep |
| Label | "SAUNA", from `role`; 4.5 bold, 0.6 deep. `label = ""` for none |
| Antenna boss | 15 dia, flat back flush with the back face; 6.8 hole; 12 counterbore from inside, leaving a 3.5 panel |
| M8 hole | 4.6, round (cable 4 + 0.6) |
| Panel USB-C | Flange recessed 2 into the 3 floor; shell hole; two M2 pilots |
| Vent | 6, teardrop; adhesive breather membrane over it |

The button sits under the breakout because its nut must stay below the breakout board.

## Wall mount

A hidden dovetail ([decision 19](10-design-decisions.md)). The bracket is screwed to the wall; the case slides down onto it and sits flush. Gravity holds it. Lift straight up to charge, no tools.

| Item | Size (mm) |
| --- | --- |
| Pocket in the case back | 16 mouth at the back face, 4.3 deep, sides undercut at 45° (24.6 at the floor). Open at the bottom, closed at the top (50 up), which carries the weight |
| Backing inside the case | 2.7 of material behind the pocket floor |
| Bracket | 4 thick, 15.6 at the wall face, 23.6 at the wide face, 43.8 long; 0.2 clearance per side |
| Bracket screws | Two 4.5 holes 16 apart, 8.5 countersink on the wide face; 4 mm countersunk wood screws |

The undercut stops the case pulling off the wall or sliding sideways.

**Tried and rejected:** a French cleat. Its hook prints in mid air, it leaves a visible gap behind the case, the case can shift sideways, and the case must lift off easily for charging. **Tried and dropped:** magnets against knocks; the owner found them unnecessary.

## Printing

![Print orientation of each part](img/case-print.png)

| Part | Material | On the bed | Supports | Notes |
| --- | --- | --- | --- | --- |
| Body | ASA (PETG acceptable, not PLA) | Back face | None | Pocket roof is a 24.6 mm bridge |
| Lid | ASA | Outer face | None | |
| Bracket | ASA | Wide face | None | |
| Lid gasket | TPU 95A | Flat, lip up | None | Lip leans 35° from vertical |
| Antenna washer | TPU 95A | Flat | None | |

### Overhang work

An STL facet audit in print orientation drove these changes:

- Where the 5 mm edge rounding meets the back face (body) or front face (lid), it ends in a 45° lip instead of curling under.
- Wall-mount pocket bridge narrowed from 35 to 25 mm.
- Antenna boss given a flat back, flush with the back face.
- Rim frame: 3 mm full-width band, then a 45° underside back to the wall.
- 45° ramp under the cable-tie bridge.
- Horizontal holes were teardrops. The owner preferred round antenna and M8 holes (no gap round the thread or cable), so only the vent is still a teardrop.

The lid screw pillars merge into the side walls with a 45° underside, so they need no support either.

What a scan of the current STLs still shows past 45°: the 24.6 mm pocket bridge; short bridges over the USB-C flange recess and shell hole; the tops of the round antenna and M8 holes, the antenna counterbore and the USB-C pilots. All are small arcs or deliberate bridges.

## Fixes after the first test print

The first body print showed four faults. All are fixed in the model; the body has not been reprinted since.

| Fault | Cause | Fix |
| --- | --- | --- |
| Rim lip frayed | A `hull()` smoothed the frame's 45° slope up to the top edge, leaving the wall inside the seal groove 0.15 mm thick at its root | Frame is now a union: a separate 3 mm solid band plus the 45° underside. Groove moved out to a 4.2 mm centre, leaving a 1.7 mm inner wall |
| Antenna thread would not pass the boss | 9 mm of solid boss; only 6.2 mm of thread is free | 12 mm counterbore from inside leaves 3.5 mm |
| Panel USB-C holes did not line up | Hole spacing read as 19 mm | 14.5 mm centres (`pusb_hole_pitch`) |
| Breakout posts about 2.9 mm out | Header in column B, not A (2.54), plus 0.35 from a caliper check of the holes | `mx_header_col = 2` in `parts.scad`; `mx_hole_in = 2.85` in `case.scad` |

## Fasteners and mounting points

No heat-set inserts (none on hand). Every screw cuts its own thread in a printed pilot hole. ASA threads strip: do not overtighten.

| Where | Fastener | Hole in the print |
| --- | --- | --- |
| Lid | 4 × M3 × 12 countersunk | 2.5 mm pilot, 10 deep, in 8 mm pillars |
| Breakout | 2 × M3 × 8 | 2.5 mm pilot, 7 deep |
| Carrier | 4 × M2 × 6 | 1.7 mm pilot, 6 deep |
| Panel USB-C | 2 × M2 × 6 | 1.8 mm pilot, through the 1 mm of floor above the flange recess |
| Bracket to wall | 2 × 4 mm countersunk wood screws | 4.5 mm through, 8.5 mm countersink |

| Mounting point | Detail |
| --- | --- |
| Carrier posts (4) | 5 mm, under the perfboard's corner holes (M2-sized), 8 mm tall. Fit the two at the Heltec's USB-C end before plugging the Heltec in; its board edge overhangs them. Clamp posts beside the board edge were tried and rejected by the owner |
| Breakout posts (2) | 6 mm, up to the breakout's underside, under its two mounting holes at the terminal edge (2.85 mm in from that edge, 2.5 mm from the sides). They also take the force of tightening the terminals |
| LiPo pocket | 1 mm clearance all round for foam tape; 2 mm fences, 7.5 mm high, so they stay under the carrier |
| Cable-tie bridge | On the floor, 7 mm beside the M8 entry; slot 4.5 × 2.2 mm |
| Wall-mount backing | Behind the pocket, inside the case |

## TPU parts (TPU 95A)

### Lid gasket (`logger-gasket.stl`)

Sits in the body's groove. TPU 95A is too hard to squeeze as a solid bead with four corner screws and a 3 mm lid, so the gasket is a base with a thin lip that the lid bends down.

| Feature | Size (mm) |
| --- | --- |
| Base | 1.9 × 0.8, in the 2.2 groove (0.15 each side, so it stays put with the lid off) |
| Lip | 0.9 wide (two TPU lines), leaning out at 55° from horizontal |
| Height | 1.9 above the groove floor, so 0.4 proud of the rim |
| Outline | About 115.5 × 59.6, about 340 long |

The lid seats on the rim, so the squeeze is always 0.4 mm, however tight the screws. Checked in the model: no overlap with the body; exactly 0.4 mm into the lid. 2 mm O-ring cord (about 340 mm) still fits the groove as an alternative.

### Antenna washer (`antenna-washer.stl`)

6.3 ID, 10 OD, 0.8 thick. Goes under the bulkhead nut on the roof and seals the thread. It uses the thread left over: 6.2 free − 3.5 panel − 1.8 nut = 0.9 mm.

Assembly: push the bulkhead up through the roof from inside (its body sits in the counterbore), fit the washer, then the nut, then screw on the aerial.

## Regenerating STLs and images

Needs OpenSCAD (2021.01 used) and, for the images, Python 3 with Pillow.

```
# images in docs/img/, from the repo root
python3 hardware/enclosures/make_views.py

# STLs, from hardware/enclosures/
openscad -D 'show="print_body"' -o logger-body.stl case.scad      # about 2 minutes
openscad -D 'show="print_lid"' -o logger-lid.stl case.scad
openscad -D 'show="print_bracket"' -o bracket.stl case.scad
openscad -D 'show="print_gasket"' -o logger-gasket.stl case.scad
openscad -D 'show="print_washer"' -o antenna-washer.stl case.scad
```

`make_views.py` writes `parts-views.png`, `case-views.png`, `case-layout.png` and `case-print.png`, and the same three case images prefixed `hottub-`. Label positions in the layout image come from `case.scad` (`show="echo_layout"`), so they follow the model. Do not edit the PNGs by hand.

Other `show` values for previewing: `all`, `body`, `lid`, `bracket`, `gasket`, `parts`, `shell`, `inside`, `mounts`, `print_tpu`. Add `-D section=true` to cut away the left half.

### Checks run

| Check | Method | Result |
| --- | --- | --- |
| Watertight | Every STL edge shared by exactly two facets | All five STLs: no bad edges |
| Overhangs | Scan of downward faces steeper than 45°, in print orientation | Only the items listed under [Overhang work](#overhang-work) |
| Clashes | Each part model intersected with the shell | Parts touch only where they rest or bolt on |
| Heltec past the rim | `assert` in `case.scad` | Passes, about 1.3 mm clear |
| Gasket | Intersected with body and lid | No overlap with the body; 0.4 mm into the lid |
| STLs current | Re-exported and compared with the committed files (2026-10-26) | Same geometry |

## Decisions and why

| Decision | Why |
| --- | --- |
| Landscape | Owner's preference; firmware draws 128 × 64 landscape |
| Wall mounted, roof sloping 15° away from the wall | Sheds splashes off the front |
| Dovetail bracket, not a French cleat | Flush, cannot slide sideways, prints without supports, lifts off to charge |
| No magnets | Owner found them unnecessary |
| M8 cable hardwired through a round hole | Connector moulded on the cable ([decision 18](10-design-decisions.md)) |
| Round antenna and M8 holes | No gap round the thread or cable |
| Self-tapping screws into printed pilots | No heat-set inserts on hand |
| Carrier on posts under its corner holes | Owner rejected clamp posts beside the board edge |
| TPU lip gasket, 0.4 mm proud | 95A too hard to compress as a solid bead |
| Lid seats on the rim | Fixed squeeze, whatever the screw torque |
| Counterbored antenna boss | Only 6.2 mm of bulkhead thread is free |
| Button under the breakout | Its nut must stay below the breakout board |
| Breakout posts under its terminal edge | Take the force of tightening the terminals |

## Open items

| Item | Notes |
| --- | --- |
| OLED orientation | Text may need `U8G2_R2` instead of `U8G2_R0` with the board in this orientation |
| Flashing access | The Heltec's own USB-C faces the inside left wall. Unplug the Heltec to flash |
| OLED window size | 25 × 14 is estimated (0.96" active area about 22 × 11). Check against the part |
| Body reprint | Not yet reprinted with all the fixes |
| M8 pin per core colour | Which pin red, yellow and black land on is unconfirmed |
| Panel USB-C screws | Grip only 1 mm of floor, with no boss inside. Check on the reprint |
| EST sizes | Board thicknesses, breakout header height, button nut thickness, USB-C shell height. Measure before relying on them |
| ASA print settings | Layer height, walls and infill not yet recorded in the [enclosures README](../hardware/enclosures/README.md) |

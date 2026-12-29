# 13 Hot tub logger case

[← Sauna logger case](12-sauna-logger-case.md) · [README](../README.md) · [Next: Sauna logger PCB →](14-sauna-carrier-pcb.md) · [Logger carrier PCB →](15-logger-carrier-pcb.md)

Design record for the printed hot tub logger case: what changed from the sauna case, why, and what is still open. Work done 2026-11-04. Requirements are in [07 Enclosures](07-enclosures.md); print settings and the hardware list are in the [enclosures README](../hardware/enclosures/README.md). Anything not mentioned here is as in [12 Sauna logger case](12-sauna-logger-case.md).

> **Status:** first print started 2026-11-04, from STLs with 4 × 6 mm insert holes. The model has since changed to 4.2 × 5 mm for the insert on hand. Nothing else has moved, so a lid or gasket from the current STLs still fits that print. See [First print](#first-print).

![Hot tub logger case: front, side, back, iso, section and underside](img/hottub-case-views.png)

## Files

Both cases come from the same source, in [`hardware/enclosures/`](../hardware/enclosures/). `role` in `parts.scad` picks the logger; `role="sauna"` is the default and its STLs did not change.

| File | Part | Material |
| --- | --- | --- |
| `hottub-body.stl`, `hottub-lid.stl` | Body, lid (engraved "HOT TUB") | ASA |
| `hottub-gasket.stl` | Lid gasket: same design, smaller outline | TPU 95A |
| `bracket.stl` | Same bracket as the sauna | ASA |
| `antenna-washer.stl` | Same washer as the sauna | TPU 95A |

## As-built record (photos, 2026-11-04)

Top and side photos of the carrier against a steel rule. Where this differs from earlier docs, the as-built wins. Photo readings are good to about 0.5 mm.

| Item | As built | Earlier assumption |
| --- | --- | --- |
| Button socket | 3-way JST-XH, row 03, columns B to D; a 2-way plug in B and C, D empty | 2-way |
| M8 socket | 3-way JST-XH, row 03, columns N to P | Position not recorded |
| Heltec | Columns C to T, as drawn | — |
| Carrier corner holes | 1.9 from the ends, 1.8 from the long edges: 56.2 × 36.4 centres | Same as the sauna board |
| Carrier top face to OLED top | About 18.1 | 17.6 |
| OLED module | Far edge about 49.7 from the USB-C end, flush with the board's far end | 48.1 |
| OLED viewing area | Centre 7.2 from the Heltec's centre towards pin 18, and 1.9 towards J3 | Centred on the module |
| LiPo lead | Leaves from under the Heltec's USB-C end, about 16 up the board | Socket position unknown |
| Antenna | U.FL pigtail at the Heltec's far end | — |
| Thick red and black wires | Leave the carrier's A end. Taken to be the panel USB-C leads: not confirmed | Pads at S02 and Q02 |

The columns come from reading the photo with allowance for parallax, and they match the wire list in [11](11-perfboard-layouts.md).

## What changed from the sauna case, and why

| Change | Why |
| --- | --- |
| Lid sits 1 mm above the OLED | No breakout or screw terminals to clear, so nothing else sets the depth. The screen is 4 mm below the surface instead of nearly 10 mm |
| Narrower and lower | No breakout, and no 15 mm bend space beside it |
| Carrier turned 180° | Its parts strip goes at the bottom, directly above where the M8 cable enters. The USB-C end faces open space on the right |
| LiPo on end on the right, lead down | The 40 mm tall carrier leaves no lower row. Lead down is the short way to the battery socket; lead up would need about 58 mm |
| Upper right lid pillar stops short of the back wall | Lets the LiPo in behind it, which saves 7 mm of width |
| Lid bolts into M3 heat-set inserts | Now on hand |
| Window centred on the viewing area | Measured from the photo, not assumed |

### Size

Outside: **107 wide × 70 high (at the wall) × 34.75 deep**. The roof falls 15°, so the front is about 61 high. The antenna boss stands 1 mm above the roof.

| | Sauna | Hot tub |
| --- | --- | --- |
| Outside W × H × D | 122 × 76 × 40 | 107 × 70 × 34.75 |
| Body, printed volume | 83 cm³ | 65 cm³ |
| Lid, printed volume | 24 cm³ | 16 cm³ |

| Step | Outside W × H × D | Why it changed |
| --- | --- | --- |
| First draft | 122 × 76 × 40 | The sauna shell, with its window position kept. Dropped: it copied limits this logger does not have |
| Own depth | 113 × 70 × 34 | Lid just above the OLED; LiPo beside the carrier; button below the LiPo |
| Narrower | 106 × 68 × 34 | LiPo behind a shortened lid pillar |
| Lead and inserts | 107 × 70 × 34.75 | 3 mm spare above the LiPo in case it is longer than its label; lid pillars 0.5 mm further in, away from the seal groove; 0.5 mm for the OLED height in the side photo |

**Considered:** the sauna's arrangement, with the LiPo and button in a row below the carrier. That gives about 86 × 84 × 34, narrower but taller, with no room to plug into the Heltec. Not used.

### Layout

| Face | What is there |
| --- | --- |
| Front (lid) | OLED window upper left, button lower right, "HOT TUB" engraved under the window, level with the button |
| Roof | Antenna bulkhead, centred |
| Underside | Panel USB-C (left), M8 cable (middle), breather vent (right) |
| Back | Wall-mount pocket, hidden when hung. Same as the sauna, so the same bracket fits |

Inside, seen from the front: the carrier on the left, parts strip at the bottom. To its right, the LiPo on the back wall with the button in front of and below it. Under the carrier, about 10 mm of free height for the panel USB-C's tails and a silica gel pouch.

![Inside the case: parts in place, and the mounting points](img/hottub-case-layout.png)

### Details

| Feature | Size (mm) |
| --- | --- |
| Inside depth, back wall to lid | 28.75: 8 standoff (as the sauna), then the stack, then 1 |
| Carrier | 60 × 40; left edge 1 clear of the left-hand lid pillars |
| OLED window | 25 × 14 opening, 1.2 chamfered bezel, 67.7 from the right-hand side and 37.2 up |
| Pane | 31 × 19.6 × 1, in a 1 deep pocket in the back of the 3 lid, leaving 2 in front of it. Same size as the sauna's. Bond it from inside with UV resin, as on the sauna lid. 1 air gap to the OLED. No pad behind the lid: the lid is already at the right height |
| Button | 16.4 hole, 25 from the right-hand side and 18 up. Turn it so the lugs lie level: they then sit below the LiPo |
| LiPo pocket | 7 to 32 from the right-hand side, 20 to 60 up. Fences on both sides, two stubs below with the lead between them, the roof above with 3 spare |
| Lid pillars | 8 dia, 9 in from the sides. Upper right stops at 20.75 from the back face, on a 45° gusset from the side wall |
| Lid inserts | M3, 5 outside × 4 long (supplier drawing). Hole 4.2 dia × 5 deep, then 3.2 clearance to 10 deep. About 1.2 of plastic between the knurl and the seal groove (1.1 along the top). M3 countersunk bolts, 8 to 12 long |
| M8 hole | 4.6, under the socket's centre pin, 18 from the back face. Cable-tie bridge 7 to its left |
| Panel USB-C | As the sauna, 78 from the right-hand side |
| Vent | 6, 39 from the right-hand side |
| Carrier posts | 5 dia, as the sauna, at the corner holes above |
| Heltec past the rim | 2.7 clear; the carrier's top edge also passes the rim |

## Assembly notes

These differ from the sauna build:

1. **M8 cable:** the 3-way housing is about 10 × 6 mm and will not pass the 4.6 mm hole. Slide the pins out of the housing, thread the cable through from outside, then refit them: yellow left, black centre, red right, seen with the Heltec's USB-C on the right ([as built](11-perfboard-layouts.md#hot-tub-logger-40--60-mm)).
2. **Inserts:** press them in before anything else goes in the body, about 0.5 mm below the rim. The lid seats on the rim, so any raised plastic round an insert must be trimmed flat.
3. **Button lead:** the socket is on the left and the button on the right, so the lead needs about 75 mm.
4. **Flashing:** with the lid off, the Heltec's USB-C has about 32 mm clear to the side wall, in front of the LiPo. Unplug the panel charger first.
5. **Antenna pigtail:** from the Heltec's far end, up the left margin and over the top of the carrier to the bulkhead, about 60 mm.

## First print

Started 2026-11-04 from the STLs before the insert change: holes 4 × 6 deep, tighter than the 4.2 now in the model, for an insert 5 outside. To check on it:

| Check | If it fails |
| --- | --- |
| Inserts press in straight, with the rim still flat | Trim the rim; open the hole in the model if it fights |
| Seal groove beside each insert keeps its shape | Move the pillars further in (`screw_in`, `screw_top`) |
| Carrier's four holes land on the posts | Correct `hole_in_x` and `hole_in_y` |
| LiPo fits its pocket, lead down | Correct the pocket |
| M8 hole sits under the socket, panel USB-C leads reach the socket | Move the hole or socket |
| Lid closes clear of the OLED | Correct `oled_h` and `D_in` |

## Printing

As the sauna: body on its back face, lid on its outer face, gasket flat with the lip up, no supports. The pillar gusset is at 45°.

## Regenerating STLs and images

```
# images in docs/img/, from the repo root (both cases)
python3 hardware/enclosures/make_views.py

# STLs, from hardware/enclosures/
openscad -D 'role="hottub"' -D 'show="print_body"' -o hottub-body.stl case.scad
openscad -D 'role="hottub"' -D 'show="print_lid"' -o hottub-lid.stl case.scad
openscad -D 'role="hottub"' -D 'show="print_gasket"' -o hottub-gasket.stl case.scad
```

### Checks run

| Check | Method | Result |
| --- | --- | --- |
| Watertight | Every STL edge shared by exactly two facets | All three hot tub STLs: no bad edges |
| Overhangs | Scan of downward faces steeper than 45°, in print orientation | Same kinds as the sauna: pocket bridge, antenna counterbore, tops of round holes, the rim frame's corners. Gusset passes |
| Clashes | Each part model intersected with the body and the lid, and with the other parts | Parts touch only where they rest or bolt on |
| Heltec past the rim | `assert` in `case.scad` | Passes |
| Sauna unchanged | Re-exported all five sauna parts and compared facets with the existing STLs | Same geometry |

Not modelled, so not clash-checked: wires, the plugs in the sockets, the pigtail, and the M8 cable's cores.

## Open items

| Item | Notes |
| --- | --- |
| Insert hole | 4.2 is the usual size for a 5 mm knurl, not tested on this printer. See [First print](#first-print) |
| Seal groove next to the inserts | Only about 1.2 of plastic. If the groove distorts, the pillars move further in, and the lid and gasket must be reprinted to match |
| Carrier top face to OLED top | 18.1 from the side photo. Over about 19 the OLED would touch the pane |
| Corner hole centres | 56.2 × 36.4 from the top photo. M2 bolts in 1.7 pilots leave little slack |
| Panel USB-C leads | Are the thick red and black wires its leads, and do they reach 78 from the right-hand side? |
| LiPo size | Assumed the same 102540 as the sauna, with at least 35 mm of lead |
| OLED text | Firmware draws `U8G2_R0`. The carrier is turned 180° from the sauna, so one of the two needs `U8G2_R2`: check with the USB-C on the right |
| Window position | Read from one photo, about ±0.5. The opening has about 1.5 to spare round the pixels each way. Check on the first lid |
| Same open items as the sauna | Panel USB-C screws gripping only 1 mm of floor; ASA print settings not recorded |

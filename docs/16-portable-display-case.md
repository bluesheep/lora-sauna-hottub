# 16 Portable display case

[← Logger carrier PCB](15-logger-carrier-pcb.md) · [README](../README.md) · [Next: Hub case →](17-hub-case.md)

Design record for the printed portable display case: what it is, why, and what to check on the first print. Work done 2026-12-20. Requirements are in [07 Enclosures](07-enclosures.md); print settings and the hardware list are in the [enclosures README](../hardware/enclosures/README.md).

> **Status:** built and working, reported by the owner 2026-12-29. Lid revised 2026-12-28 after the owner found that the snap hooks did not hold the Heltec well and that the USB-C slot was too open. The hooks are replaced by a fixed ledge and a bolted clamp bar, and a TPU cover fills the slot. The body did not change. The first TPU cover then tore a little and shut loosely, so it was redesigned 2026-12-29; the new cover is exported, not printed yet.

![Portable display case: front, side, back, iso, section and top](img/display-case-views.png)

![Inside the portable display case: parts in place, the body's mounting points, and the lid's ledge and clamp for the Heltec](img/display-case-layout.png)

## Choices (owner, 2026-12-20)

| Question | Picked | Not picked |
| --- | --- | --- |
| Shape | Desk wedge: sits on a table or shelf, screen leaning back 20° | Flat handheld box; wall mount on a logger bracket |
| Charging | The Heltec's own USB-C, through a slot in the right-hand wall. Charges and flashes with the case shut | Panel USB-C, as on the loggers |
| Antenna | Whip on an SMA bulkhead through the top, as on the loggers | Stock antenna inside the case |
| Carrier | None. The bare Heltec is clamped into the lid and the button is soldered to it | The 40 × 60 carrier (perfboard or PCB) that the loggers use. Drawn first, at 66.5 × 66 × 53 |

Recorded as [decision 29](10-design-decisions.md). Dropping the carrier narrows decisions 20 and 28 to the two loggers.

## Files

In [`hardware/enclosures/`](../hardware/enclosures/).

| File | Part | Material |
| --- | --- | --- |
| `display-case.scad` | Source. Takes the part sizes from `parts.scad` | |
| `display-body.stl` | Body: base, back, sides and top | PLA or PETG |
| `display-lid.stl` | Lid: the sloping front, with the window and the Heltec's rails and ledge | PLA or PETG |
| `display-clamp.stl` | Clamp bar that holds the Heltec in the lid | PLA or PETG |
| `display-usb-cover.stl` | Flap over the USB-C slot | TPU 95A |
| `antenna-washer.stl` | The loggers' washer under the bulkhead nut. Optional indoors | TPU 95A |

## Shape and size

Outside: **58.6 wide × 48 high × 51.5 deep** at the base. The front leans back 20°, so the flat top is about 25 mm deep. With the whip on, it stands about 108 mm tall. Printed volume: body 27.5 cm³, lid 8.8 cm³, clamp 0.3 cm³, USB-C cover 0.5 cm³. The carrier version was 66.5 × 66 × 53, so this one has about 38 % less volume.

| Size | What sets it |
| --- | --- |
| Width | The Heltec (50.2) plus an end stop and a little clearance at each end, and two 2.5 mm walls |
| Height | Up the slope: a lid bolt below the Heltec, the Heltec (25.5), a lid bolt above it. The board fills the width, so the bolts cannot go beside it |
| Depth | The button: it hangs 19.8 mm below the top, so it sits behind the Heltec's top edge, and its nut must sit flat inside the top whichever way it ends up turned. The LiPo, flat on the floor behind the Heltec, needs the same depth |

## Layout

| Face | What is there |
| --- | --- |
| Front (lid) | OLED window 4.7 mm left of centre, over the OLED's viewing area; four countersunk M3 bolts in the corners |
| Top | Whip bulkhead on the left, button on the right |
| Right side | Slot for the Heltec's USB-C, open to the lid's edge, with a TPU cover |
| Back and base | Plain. Four stick-on rubber feet under the base |

Inside, the Heltec lies parallel to the lid with its USB-C at the right and its J3 edge at the bottom. The OLED sits 1 mm behind the lid's inside face. The LiPo lies flat on the floor behind the Heltec, lead to the right.

## How the lid holds the Heltec

A bare Heltec has nothing to screw to. The case touches it only on the strips along its two long edges where the pin pads are: the first 1.85 mm from each edge. The pin rows are 1.32 mm from the edge and the pads about 1.7 mm across, so nothing else can be on those strips, top or bottom.

| Part (on the lid) | What it does |
| --- | --- |
| Two rails | Press on the pad strips from the OLED side, 6.5 mm tall, so the OLED stays 1 mm off the pane. Each runs the board's full length and turns down into the end stops at its corners. Where it doesn't press it runs 1 mm above the board: over J3-18 and J3-1, where the button wires are soldered, and past the ends of the J2 pin row |
| Fixed ledge | Along the J3 edge, 31 mm long, solid with the rail. Its 45° face reaches 1.2 mm under the board and meets its back corner |
| Clamp bar | Along the J2 edge, 31 mm long, with the same 45° face. One M3 × 10 countersunk bolt pulls it onto a post on the lid. It pushes the board down into the ledge and forward onto both rails, so there is no play, and it takes up about 0.8 mm of difference in the board's size |
| Four end stops | At the corners, 4 mm along each end of the board, where the rails turn down past it. A USB-C plug pushes the board against the left pair (up to 20 N in the USB-C spec); pulling the plug out pulls it against the right pair. The rail behind each stop braces it, so it doesn't bend at its root. The U.FL pigtail (17.5 mm gap) and the USB-C plug (2.5 mm clear each side) pass between each pair |

The clamp is a separate part. Everything else prints standing up from the lid's inside face.

Why not hooks: the first lids used four snap hooks whose lips reached only 0.4 mm under the board, less the 0.2 mm of clearance at each edge, so a small shift left a hook holding by 0.2 mm. They could not grip harder without overbending in PLA, and they did not take up any difference in the board's thickness (1.6 mm, estimated).

## USB-C cover

The slot has to pass the largest plug the USB-C spec allows, because the Heltec's receptacle sits 3.7 mm in from the outside of the wall and the plug's body has to follow it in. So the slot stays that size and a one-piece TPU flap closes it when there is no cable.

- **Anchor:** slides down into the open top of the slot, above the largest plug, before the lid goes on. The lid then traps it, so the cover can't get lost.
- **Flap:** folds towards the front of the case on a hinge 0.8 mm thick and 2.2 mm long, ramped into the thicker parts at both ends. Its plug fills the slot and it laps 1.4 mm over the slot's edges. Pull the tab to open it; the tab's tip is thinned underneath for a fingernail.
- **Catch:** a bead along each short side of the plug snaps 0.6 mm behind the wall. The beads' slope starts 0.25 mm inside the wall, so they pull the flap against it.

The first cover (2026-12-28) tore a little and shut loosely. Its hinge was 0.6 mm thick and only 1 mm long, with a sharp step at each end. Its beads were shorter, reached 0.4 mm, sat on 1.4 mm walls that bent away, and started just behind the wall, so nothing pulled the flap shut.

It keeps dust and fluff out; it is not a water seal.

## Fixings and mounting points

| Item | How |
| --- | --- |
| Lid | Four M3 countersunk bolts, 10 mm, into M3 heat-set inserts (5 mm outside × 4 long, in 4.2 × 5 mm holes). The bosses are short and joined to the side walls by gussets that slope back to the wall |
| Heltec | Clamped into the lid (above): one M3 countersunk bolt, 10 mm, into an M3 heat-set insert in the lid's post. Same bolt and insert as the lid |
| LiPo | Foam tape on the floor, between two low ribs at its ends. The space kept clear under the Heltec stops it sliding forward |
| Window | 31 × 17.6 × 1 mm pane, bonded into a pocket behind the window with UV resin. It is 2 mm shorter than the loggers' pane, so the lower rail fits beside it |
| Whip | Push the SMA bulkhead up through the top from inside: 3.5 mm of plastic (the 2.5 mm top plus a 1 mm pad inside), as on the loggers. Washer (optional) and nut on top |
| Button | 16 mm, through the top, nut inside |

## Wiring and assembly

1. Solder the button's two wires, about 100 mm long, into the Heltec's J3-18 (GPIO 7) and J3-1 (GND) holes, from underneath. Trim and keep the joints low on the OLED side.
2. Set the insert in the lid's post. Tip the Heltec's J3 edge under the ledge, OLED towards the window, and lay the board down on the rails. Bolt the clamp on over the J2 edge until the board can't move, no tighter. Fit the U.FL pigtail.
3. Fit the button and the whip bulkhead in the body. Tape the LiPo to the floor. Slide the USB-C cover's anchor down into the slot, flap outside.
4. Plug the LiPo into the Heltec's battery socket and the pigtail onto the bulkhead. Fold the wires into the space under the Heltec and bolt the lid on.

GPIO 7 and GND are at opposite ends of the J3 row, so the two button wires run separately. The firmware is unchanged: the button is still GPIO 7 to GND.

## Charging and flashing

The slot takes the largest plug the USB-C spec allows (12.35 × 6.5 mm overmould). With only one USB-C on this unit, a charger can never be on two ports at once.

## Printing

| Part | Orientation | Notes |
| --- | --- | --- |
| Body | Back face down | No supports. The bosses lean 20° from upright and their gussets slope back to the side walls at under 45°. The button hole is a teardrop pointing at the front; its flat sits 0.4 mm outside the hole, under the button's bezel |
| Lid | Outer face down | No supports. Rails, ledge, post and stops print standing up; the ledge's underside is at 45° |
| Clamp | Flat face down | No supports. Bolt recess on the bed |
| USB-C cover | Outer face down | No supports. TPU 95A, 100 % infill, slowly, as for the gaskets |

PLA (the owner's choice) or PETG: it lives indoors, but PLA softens at about 55 °C, so don't leave it in a hot car. Print views: [img/display-case-print.png](img/display-case-print.png).

## Checks

[`make_views.py`](../hardware/enclosures/make_views.py) runs fifteen clash checks before it draws the display images, and stops if any fails. Each must come out empty or touching only (under 1 mm³). The button nut against the inside of the top reads 0.85 mm³, from the faceted spheres of the rounded edges.

| Check | Against |
| --- | --- |
| Body, lid | Heltec, plus the room kept clear: 5 mm under the board and 3.3 mm over its USB-C end, both inside the pad strips |
| LiPo | Body; Heltec, the room under it, and the lid |
| Button, with its nut at any angle and 3 mm of wire room under the lugs | Body, lid, Heltec |
| SMA bulkhead body inside (Ø12 × 14, estimated) | Heltec, body, lid |
| Largest USB-C plug, butted against the receptacle | Body, lid, Heltec |
| Body | Lid |
| Clamp | Body, lid, Heltec, LiPo, button and its wires, SMA body |
| Lid going on, with the Heltec and clamp in it | Body, LiPo, button, SMA body, USB-C cover |
| Heltec being tipped in under the ledge | Lid |
| USB-C cover, shut | Body, lid, Heltec, clamp. Reads 0.7 mm³: the anchor is 0.1 mm oversize each side so it stays put, and the beads press on the wall |
| USB-C cover's anchor | Largest USB-C plug |

All pass (2026-12-29). The sauna and hot tub STLs re-export byte-identical (2026-12-20). After the 2026-12-21 and 2026-12-28 lid changes the display body re-exports byte-identical, so a body already printed still fits.

## First print: what to check

1. **Heltec fit:** it tips in under the ledge, sits flat on both rails and can't move once the clamp is bolted down. Its outline is the datasheet's 50.2 × 25.5. Nothing on your board should sit within 1.85 mm of a long edge apart from the pads.
2. **U.FL and receptacle:** the pigtail leaves the far end through the 17.5 mm gap between the left end stops. The U.FL position is not modelled; the hot tub notes put it at the far end.
3. **USB-C slot and cover:** a cable plugs into the Heltec through the slot with the flap folded back. Shut, the flap stays shut. If it is too tight or springs open, change `cap_bead` (0.6; try steps of 0.15) and reprint the cover only.
4. **SMA bulkhead:** its body inside is assumed to fit Ø12 × 14 mm under the top.
5. **Screen text direction:** settled 2026-12-28. The text read upside down in the case, so the `display` build now sets `OLED_FLIP`, as the hot tub logger does.
6. **Stability:** with rubber feet on, pressing the button should not shift it.

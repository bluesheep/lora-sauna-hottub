# Enclosures

## Print a case

1. Pick your unit below and download its files. They are already turned the right way up to print, and none needs supports.
2. Print them, then gather the [screws and other hardware](#hardware-for-one-case).
3. Follow the design record's assembly notes.

| Unit | Print these | Material | How well tested | Assembly |
| --- | --- | --- | --- | --- |
| Hub | `hub-body`, `hub-lid`, `hub-prg-pin`, `display-clamp` | PLA or PETG | Built and working | [17](../../docs/17-hub-case.md#assembly) |
| Portable display | `display-body`, `display-lid`, `display-clamp`; `display-usb-cover` in TPU | PLA or PETG | Built and working. The latest USB-C cover is not printed yet | [16](../../docs/16-portable-display-case.md#wiring-and-assembly) |
| Hot tub logger | `hottub-body`, `hottub-lid`, `bracket`; `hottub-gasket` and `antenna-washer` in TPU | ASA or PETG, not PLA | First print started; [fit still to check](../../docs/13-hot-tub-logger-case.md#first-print) | [13](../../docs/13-hot-tub-logger-case.md#assembly-notes) |
| Sauna logger | `logger-body`, `logger-lid`, `bracket`; `logger-gasket` and `antenna-washer` in TPU | ASA or PETG, not PLA | Body printed once. Its faults are fixed in these files, but not reprinted | [Build guide step 12](../../docs/08-build-guide.md#12-print-and-assemble-the-enclosures) |

Your button, battery and sockets may differ from the ones used here. Measure them against the sizes in [`parts.scad`](parts.scad) before a long print.

The rest of this page is reference.

## About these files

Printable cases and brackets. Requirements and file conventions are in [docs/07-enclosures.md](../../docs/07-enclosures.md). The sauna logger case is drafted, exported and partly test-printed: fixes from the first body print are in the model. The hot tub logger case is drafted and exported; first print started 2026-11-04. The portable display case is printed, assembled and in use (2026-12-29).

## Part models

[`parts.scad`](parts.scad) has reference models of the logger parts, with `role` picking the carrier (carrier, Heltec, MAX31865 breakout, JST-XH socket, button, LiPo, whip antenna, panel USB-C, M8 cable) at the sizes in [docs/01](../../docs/01-hardware.md), the supplier drawings and the bench photos. Sizes marked EST in the file are estimates from photos: measure the real part before committing a case to it. Views: [docs/img/parts-views.png](../../docs/img/parts-views.png).

## Logger case

[`case.scad`](case.scad) is the sauna logger case, built around the part models: a wall-mounted box with a roof that falls away from the wall, rounded edges, a lid on the front, and a back that sits flat against the wall on a hidden dovetail bracket.

- **Layout (front view):** OLED window upper left, button lower right, "SAUNA" engraved under the window, whip antenna centred on the roof. Underneath: M8 cable (right), panel USB-C (middle), breather vent (left).
- **Inside:** carrier in landscape in the upper row, breakout on the right above the cable entry; LiPo lower left; button behind the lid lower right. Labelled layout and mounting points: [docs/img/case-layout.png](../../docs/img/case-layout.png).
- **Mounting points:** four posts under the perfboard's corner mounting holes (1.7 mm pilots for M2 bolts) and two under the breakout's mounting holes (2.5 mm pilots for M3; they also take the force when you tighten its terminals); a LiPo pocket with 1 mm clearance for foam tape; and a cable-tie point beside the M8 entry. Screw the right-hand carrier corners before plugging in the Heltec. Hot glue works anywhere else.
- **Seal and fixings:** a printed TPU 95A gasket in the groove in the body rim, with a thin lip that the lid bends down by 0.4 mm (the lid seats on the rim, so the squeeze is the same however tight the bolts are); four M3 countersunk bolts into 2.5 mm pilot holes. 2 mm O-ring cord also fits the groove if you'd rather.
- **Antenna:** push the SMA bulkhead up through the roof from inside; its body sits in a 12 mm counterbore so the thread only passes through 3.5 mm of plastic. Fit the TPU washer, then the nut, on top, and screw the aerial on. Sized for an 11 mm thread with 6.2 mm free once the aerial is on and a 1.8 mm nut.
- **Wall mount:** screw the bracket to the wall, wide face out. The case slides down onto it from above and sits flush; the pocket in the back is open at the bottom, closed at the top, and undercut at 45°, so the case can't pull off the wall or slide sideways. Gravity holds it down. To charge, lift it straight up and off; no tools.
- **Size:** 122 × 76 × 40 mm outside, flush to the wall.
- **Views:** [docs/img/case-views.png](../../docs/img/case-views.png). Regenerate all four images with `python3 hardware/enclosures/make_views.py` (OpenSCAD and Pillow) after changing either `.scad` file; do not edit the PNGs by hand.

Not settled yet: the OLED window size (estimated) and flashing access (the Heltec USB-C faces the left wall, so flash it unplugged from the carrier).

## Hot tub logger case

The same [`case.scad`](case.scad) with `-D 'role="hottub"'`: same style, seal design, bracket and antenna washer, in its own smaller shell. Design record: [docs/13](../../docs/13-hot-tub-logger-case.md).

- **Layout (front view):** OLED window upper left, button lower right, "HOT TUB" engraved under the window, whip antenna centred on the roof. Underneath: panel USB-C (left), M8 cable (middle), breather vent (right).
- **Inside:** carrier on the left, parts strip at the bottom; LiPo on end on the back wall on the right, lead down, with the button in front of and below it. Labelled layout: [docs/img/hottub-case-layout.png](../../docs/img/hottub-case-layout.png).
- **Screen:** the lid sits 1 mm above the OLED, with the same 31 × 19.6 × 1 mm pane bonded into a pocket in the back of the lid.
- **Fixings:** four M3 heat-set inserts in the lid pillars; four M2 bolts for the carrier, two for the panel USB-C.
- **Flashing:** lid off, about 32 mm clear of the Heltec's USB-C.
- **Size:** 107 × 70 × 34.75 mm outside, flush to the wall.
- **Views:** [docs/img/hottub-case-views.png](../../docs/img/hottub-case-views.png).

First print started 2026-11-04: what to check on it is in [docs/13](../../docs/13-hot-tub-logger-case.md#first-print).

## Portable display case

[`display-case.scad`](display-case.scad), its own source: a desk wedge that sits on a table or shelf with the screen leaning back 20°. Indoors, so no seal, bracket or vent. Design record: [docs/16](../../docs/16-portable-display-case.md).

- **Layout:** window on the sloping front (the lid), whip bulkhead on the left of the top, button on the right of the top, slot for the Heltec's own USB-C in the right-hand side. Charge and flash through the slot with the case shut; a captive TPU flap covers it.
- **Inside:** no carrier. The bare Heltec (no headers) is clamped into the lid, parallel to it, USB-C at the right: it rests on two rails by the pin-pad strips along its long edges, with a fixed ledge behind the lower edge, a bolted clamp bar behind the upper one, and end stops at the corners. The LiPo lies flat on the floor behind it. Labelled layout, with the lid from inside: [docs/img/display-case-layout.png](../../docs/img/display-case-layout.png).
- **Fixings:** lid on four M3 countersunk bolts into heat-set inserts in short bosses gusseted to the side walls.
- **Size:** 58.6 wide × 48 high × 51.5 deep; about 108 mm tall with the whip.
- **Views:** [docs/img/display-case-views.png](../../docs/img/display-case-views.png).
- **Clash checks:** `make_views.py` runs fifteen (Heltec and the room kept clear round it, LiPo, button, SMA body, largest USB-C plug) and stops if one fails.

## Hub case

[`display-case.scad`](display-case.scad) with `-D 'unit="hub"'`: the display's wedge without the LiPo and button. Design record: [docs/17](../../docs/17-hub-case.md).

- **Print:** `hub-body.stl`, `hub-lid.stl`, `hub-prg-pin.stl` and the display's `display-clamp.stl`.
- **Hardware:** the display's list below, less the foam tape.
- **Size:** 58.6 wide × 48 high × 47 deep; about 108 mm tall with the whip.
- **Push-pin:** drop it into the lid before the Heltec. It must not press PRG at rest, or the hub won't start after a power cut.

## STL files

| File | Part | Print orientation (as exported) | Supports |
| --- | --- | --- | --- |
| [`logger-body.stl`](logger-body.stl), [`hottub-body.stl`](hottub-body.stl) | Body | Back face down | None. The roof of the wall-mount pocket is a 25 mm bridge; check your bridge settings |
| [`logger-lid.stl`](logger-lid.stl), [`hottub-lid.stl`](hottub-lid.stl) | Lid | Outer face down | None |
| [`bracket.stl`](bracket.stl) | Wall bracket, both loggers | Wide face down | None |
| [`logger-gasket.stl`](logger-gasket.stl), [`hottub-gasket.stl`](hottub-gasket.stl) | Lid gasket, TPU 95A | Flat, lip up | None. The lip leans out at 35° |
| [`antenna-washer.stl`](antenna-washer.stl) | Antenna washer, TPU 95A, both loggers (optional on the display) | Flat | None |
| [`display-body.stl`](display-body.stl) | Portable display body | Back face down | None |
| [`display-lid.stl`](display-lid.stl) | Portable display lid | Outer face down | None |
| [`display-clamp.stl`](display-clamp.stl) | Clamp bar for the Heltec, portable display and hub | Flat face down | None |
| [`hub-body.stl`](hub-body.stl) | Hub body | Back face down | None |
| [`hub-lid.stl`](hub-lid.stl) | Hub lid | Outer face down | None |
| [`hub-prg-pin.stl`](hub-prg-pin.stl) | Hub push-pin over PRG | Foot down | None |
| [`display-usb-cover.stl`](display-usb-cover.stl) | Portable display USB-C cover, TPU 95A | Outer face down | None |

Print views: [docs/img/case-print.png](../../docs/img/case-print.png). Re-export after changing `case.scad`:

```
openscad -D 'show="print_body"' -o logger-body.stl case.scad      # about 2 minutes
openscad -D 'show="print_lid"' -o logger-lid.stl case.scad
openscad -D 'show="print_bracket"' -o bracket.stl case.scad
openscad -D 'show="print_gasket"' -o logger-gasket.stl case.scad
openscad -D 'show="print_washer"' -o antenna-washer.stl case.scad

# hot tub
openscad -D 'role="hottub"' -D 'show="print_body"' -o hottub-body.stl case.scad
openscad -D 'role="hottub"' -D 'show="print_lid"' -o hottub-lid.stl case.scad
openscad -D 'role="hottub"' -D 'show="print_gasket"' -o hottub-gasket.stl case.scad

# portable display
openscad -D 'show="print_body"' -o display-body.stl display-case.scad
openscad -D 'show="print_lid"' -o display-lid.stl display-case.scad
openscad -D 'show="print_clamp"' -o display-clamp.stl display-case.scad
openscad -D 'show="print_cap"' -o display-usb-cover.stl display-case.scad

# hub
openscad -D 'unit="hub"' -D 'show="print_body"' -o hub-body.stl display-case.scad
openscad -D 'unit="hub"' -D 'show="print_lid"' -o hub-lid.stl display-case.scad
openscad -D 'unit="hub"' -D 'show="print_prg"' -o hub-prg-pin.stl display-case.scad
```

## Hardware for one case

The sauna logger's list. The hot tub logger differs: four M3 heat-set inserts in the lid (5 mm outside × 4 mm long) and M3 countersunk bolts 8 to 12 mm long, no breakout bolts, and about 305 mm of O-ring cord if you use cord.

| Item | Qty | Notes |
| --- | --- | --- |
| M3 countersunk bolt, 12 mm | 4 | Lid. Cuts its own thread in the 2.5 mm × 10 mm pilots; don't overtighten, ASA threads strip |
| M3 bolt, 8 mm | 2 | Breakout (2.5 mm × 7 mm pilots) |
| M2 bolt, 6 mm | 6 | Four for the carrier (the perfboard's corner holes are M2; 1.7 mm pilots), two for the panel USB-C (1.8 mm pilots) |
| 2 mm O-ring cord | about 340 mm | Only if you don't use the printed gasket |
| Clear polycarbonate or acrylic, 1 mm | 31 × 19.6 mm | OLED window, bonded inside the lid |
| Adhesive breather vent | 1 | Over the 6 mm hole in the floor |
| 4 mm grommet or silicone, cable tie | 1 each | M8 cable entry and strain relief |
| Wood screws, 4 mm countersunk | 2 | Bracket to the wall |

### Portable display

| Item | Qty | Notes |
| --- | --- | --- |
| M3 heat-set insert, 5 mm outside × 4 mm long | 5 | Lid bosses, clamp post (4.2 × 5 mm holes) |
| M3 countersunk bolt, 10 mm | 5 | Lid, clamp |
| Clear polycarbonate or acrylic, 1 mm | 31 × 17.6 mm | OLED window, bonded inside the lid (2 mm shorter than the loggers') |
| U.FL to SMA bulkhead and whip | 1 | Through the top; TPU washer optional |
| Foam tape | — | LiPo to the floor |
| Stick-on rubber feet, about 8 mm | 4 | Under the base |

No panel USB-C, breather vent or silica gel.

## Print settings (to fill in once tested)

| Part | Material | Layer height | Walls | Infill | Supports |
| --- | --- | --- | --- | --- | --- |
| Logger body | ASA | | | | None |
| Logger lid | ASA | | | | None |
| Lid gasket, antenna washer, display USB-C cover | TPU 95A | 0.2 mm | 2 | 100% | None. Print slowly (about 20 mm/s); lay the gasket in the groove lip-up |
| Bracket | ASA | | | | None |
| Portable display body, lid, clamp | PLA / PETG | | | | None |

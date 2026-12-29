# 07 Enclosures

[← Power](06-power.md) · [README](../README.md) · [Next: Build guide →](08-build-guide.md)

Two printed logger enclosures in one style and one source, one colour per role, each sliding onto the same permanently fixed bracket. The hot tub's is smaller, having no breakout ([decision 26](10-design-decisions.md)). The portable display has its own indoor desk case ([decision 29](10-design-decisions.md)) and the hub a shallower version of it ([decision 30](10-design-decisions.md)).

> **Status:** sauna logger case drafted in OpenSCAD ([`hardware/enclosures/case.scad`](../hardware/enclosures/case.scad)) and exported to STL (body, lid, bracket, TPU gasket, antenna washer); partly test-printed, with fixes from the first body print in the model. 122 × 76 × 40 mm outside, landscape. Print orientation, supports and the screws and seal it needs are in the [enclosures README](../hardware/enclosures/README.md); the design record is [12 Sauna logger case](12-sauna-logger-case.md).
>
> Hot tub logger case drafted from the same source (`role="hottub"`) and exported to STL; first print started. 107 × 70 × 34.75 mm outside. Design record: [13 Hot tub logger case](13-hot-tub-logger-case.md).
>
> Portable display case drafted ([`display-case.scad`](../hardware/enclosures/display-case.scad)), printed, assembled and in use (2026-12-29). 58.6 × 48 × 51.5 mm, a desk wedge, no carrier: the bare Heltec is clamped into the lid. Design record: [16 Portable display case](16-portable-display-case.md).

![Sauna logger case: front, side, top, iso, section and underside](img/case-views.png)

![Inside the sauna logger case: parts in place, and the mounting points](img/case-layout.png)

![Hot tub logger case: front, side, top, iso, section and underside](img/hottub-case-views.png)

![Portable display case: front, side, back, iso, section and top](img/display-case-views.png)

## Logger enclosure requirements

| Feature | Requirement |
| --- | --- |
| Material | ASA preferred (UV and heat resistant); PETG acceptable. Not PLA |
| Colour | One colour per role, light shades to limit solar heating |
| M8 cable entry | Round hole in the bottom face with a gland or grommet sized to the cable's 4 mm outside diameter (a 4 mm grommet or gland, or a hole of about 4.5 mm with strain relief inside), so water drains away from the case. The cable's M8 connector hangs outside |
| Button | 16 mm hole through the 3 mm lid, lower right on the front, never the top; the button's nut and O-ring clamp straight onto the lid. Leave room for a 21.7 mm across-corners nut and about 20 mm behind the panel's outer face for the body and lugs (23.5 mm overall, including the lugs, less the 3.7 mm the cap stands proud) |
| Lid seal | Printed TPU gasket or 2 mm O-ring cord in a groove. Sauna: M3 self-tapping screws into 2.5 mm pilot holes. Hot tub: M3 bolts into heat-set inserts |
| OLED window | Cut-out behind ~1 mm clear polycarbonate or acrylic, bonded from inside with UV resin (worked well on the sauna lid) or silicone |
| Condensation | Adhesive breather vent membrane plus a silica gel pouch |
| Internals | Carrier screwed to four posts at its corner holes (M2 into 1.7 mm pilots); breakout on two posts at its mounting holes (M3 into 2.5 mm pilots); LiPo pocket with 1 mm clearance for foam tape, away from the antenna |
| Antenna | Stock antenna inside the case, or a U.FL-to-SMA bulkhead for an external whip. The sauna logger uses a black whip on an SMA bulkhead through the roof: the connector body sits in a 12 mm counterbore inside, so the thread passes through 3.5 mm of plastic, with a TPU washer under the nut |
| Charging | Panel-mount 2-wire USB-C socket (charge only) on the bottom face, M2 screws at 14.5 mm centres. The part in hand: flange 19 × 5.2 × 2 mm, shell about 10.6 mm wide, 9.5 mm deep behind the face (11.5 mm to the end of the tails), wires 56 mm. Silicone dust plug when unused; pot the back of the panel. Firmware flashing still needs the lid off |
| Mounting | Flush to the wall: the case slides down onto a hidden dovetail bracket; lift off by hand to charge |

## Brackets

- One bracket at the hot tub surround and one on the sauna's **outside** wall.
- Printed ASA dovetail ([`bracket.stl`](../hardware/enclosures/bracket.stl)), screwed to the structure wide face out with two 4 mm countersunk wood screws ([decision 19](10-design-decisions.md)).
- The sensor's M8 plug hangs beside the bracket with a drip loop, capped when no logger is fitted.
- Sauna (wood-fired): keep the bracket well away from where the stove flue leaves the building.

## Portable display

A desk wedge in PETG or PLA, unsealed: window in the lid, button and whip in the top, LiPo inside, and a slot (with a TPU cover) for the Heltec's own USB-C, which charges and flashes it with the case shut. No carrier: the bare Heltec is clamped into the lid. Full record: [16](16-portable-display-case.md).

## Hub

The portable display's desk wedge without the LiPo and button, 47 mm deep, in PETG or PLA, unsealed. Always powered through the Heltec's own USB-C. A push-pin in the lid presses PRG to wake the screen. Built and working (2026-12-29). Full record: [17](17-hub-case.md).

## File conventions (for `hardware/enclosures/`)

| File | Content |
| --- | --- |
| `case.scad` | Logger case source (OpenSCAD): body, lid, bracket, gasket, antenna washer |
| `parts.scad` | Reference models of the parts, for sizing the case |
| `logger-body.stl` | Logger case body |
| `logger-lid.stl` | Logger lid |
| `logger-gasket.stl` | TPU gasket |
| `antenna-washer.stl` | TPU washer under the antenna nut |
| `bracket.stl` | Mounting bracket, both loggers |
| `hottub-body.stl`, `hottub-lid.stl`, `hottub-gasket.stl` | Hot tub logger body, lid and TPU gasket |
| `make_views.py` | Renders the case and part images in `docs/img` |
| `display-case.scad`, `display-body.stl`, `display-lid.stl` | Portable display case: source, body and lid |
| `README.md` | Print settings: material, layer height, walls, infill, supports |

Include the editable source (STEP or the CAD tool's native file) alongside every STL.

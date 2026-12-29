# 17 Hub case

[← Portable display case](16-portable-display-case.md) · [README](../README.md) · [Next: Using it →](18-using-it.md)

Design record for the printed hub case. Work done 2026-12-29. It is the [portable display case](16-portable-display-case.md) without the LiPo and the 16 mm button, so only the differences are here.

> **Status:** built and working, reported by the owner 2026-12-29. All parts fit as exported.

![Hub case: front, side, back, iso, section and top](img/hub-case-views.png)

![Inside the hub case: parts in place, mounting points, and the lid from inside](img/hub-case-layout.png)

## Choices (owner, 2026-12-29)

| Question | Picked | Not picked |
| --- | --- | --- |
| Power | USB only, permanently plugged in; no LiPo | |
| Shape | Desk wedge matching the portable display | Wall-mounted box; plain flat box |
| Antenna | Whip on an SMA bulkhead through the top | Stock antenna inside |
| Board | Bare Heltec, no headers | |

Recorded as [decision 30](10-design-decisions.md).

## Parts to print

Source: `display-case.scad` with `-D 'unit="hub"'`, in [`hardware/enclosures/`](../hardware/enclosures/).

| File | Part | Same as the display's? |
| --- | --- | --- |
| `hub-body.stl` | Body | No: 47 deep (display 51.5), no button hole, no LiPo ribs |
| `hub-lid.stl` | Lid | The display's plus a hole for the push-pin |
| `hub-prg-pin.stl` | Push-pin over the PRG button | Hub only |
| `display-clamp.stl` | Clamp bar for the Heltec | Yes, the same file |
| `display-usb-cover.stl` | USB-C cover, TPU | Not needed: the lead stays plugged in |

PLA or PETG, no supports, in the orientation exported. Print views: [img/hub-case-print.png](img/hub-case-print.png). Outside: **58.6 wide × 48 high × 47 deep**, about 108 tall with the whip.

## Push-pin

The hub's screen switches off 5 min after the last logger message. Between sessions only the Heltec's PRG button wakes it. The pin stands 2.2 mm out of the lid, below and to the right of the window. Its foot is trapped between the lid and the board, so it can't fall out.

- **Position:** the datasheet disagrees with itself. Its V3.2 photo puts PRG 3.2 mm from the USB-C end, its drawing 4.5 mm. The foot covers both.
- **Must not press PRG at rest:** PRG is GPIO 0. Held down at power-up, the ESP32 waits for a download and the hub does not start, for example after a power cut. The foot rests 0.8 mm above an assumed 2 mm tall button, so it clears one up to 2.8 mm.

## Assembly

1. Set five M3 heat-set inserts: four in the body, one in the lid's clamp post. Bond the window pane into the lid.
2. Drop the push-pin into the lid from inside, then tip the Heltec's J3 edge under the ledge, lay it on the rails and bolt on the clamp.
3. **Check the pin:** it must move freely, and click PRG when pushed. If PRG is held down at rest, sand the foot.
4. Fit the SMA bulkhead through the top and its pigtail to the Heltec. Never power the hub without its antenna.
5. Bolt the lid on (four M3 × 10 countersunk) and stick four rubber feet under the base.

## Firmware

This lid holds the Heltec the same way up as the display's, so the `hub` build now sets `OLED_FLIP`. A hub flashed before 2026-12-29 shows its screen upside down in the case. The hub was reflashed with this on 2026-12-29.

## Checks

`make_views.py hub` runs twelve clash checks; all pass (2026-12-29). Ten are the display's, for the parts the hub has. The other two are the push-pin at rest (clear of PRG and everything else) and pressed fully in (touching nothing but PRG). The display's four STLs re-export byte-identical.

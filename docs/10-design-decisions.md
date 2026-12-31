# 10 Design decisions

[← Safety](09-safety.md) · [README](../README.md) · [Next: Perfboard layouts →](11-perfboard-layouts.md)

Decisions taken, with the reasoning, and the questions still open. Add a row when a decision changes; do not delete old rows, mark them superseded.

## Decided

| # | Decision | Choice | Reasoning | Date |
| --- | --- | --- | --- | --- |
| 1 | Radio stack | Raw LoRa point-to-point, not LoRaWAN | No gateway or network server needed; one-way broadcast suits the job | 2026-10-19 |
| 2 | Frequency | 869.525 MHz, SF9, 14 dBm | 10% duty-cycle sub-band; SF9 gives margin through walls | 2026-10-19 |
| 3 | Acknowledgements | None | Loggers would have to listen, costing power; seq gaps reveal loss | 2026-10-19 |
| 4 | Sensor connection | Permanent sensors, detachable loggers via M8 3-pin | Loggers come indoors to charge; sensors stay installed | 2026-10-19 |
| 5 | PT100 wiring | 3-wire | Fits M8 3-pin; cancels lead and contact resistance | 2026-10-19 |
| 6 | Logger operation | Button starts a 12-hour session; otherwise parked in deep sleep | Only transmits when someone is using the tub or sauna; long battery life | 2026-10-19 |
| 7 | Short press during session | Show status only; does not extend the session | Predictable end time | 2026-10-19 |
| 8 | Remote session start | Not supported | Would require loggers to listen | 2026-10-19 |
| 9 | Terminal output | **Superseded by 23.** Telegram alerts over Wi-Fi; no data logging | Alerts are what matters; avoids storage and hosting | 2026-10-19 |
| 10 | Telegram alerts | Ready, session started / ended, low battery | "Logger gone quiet" left to the OLEDs | 2026-10-19 |
| 11 | Ready thresholds | Hot tub 40 °C, sauna 80 °C, 2 °C re-arm | Editable on the settings page | 2026-10-19 |
| 12 | Terminal configuration | Captive portal for Wi-Fi; password-protected settings page on LAN | No credentials compiled into firmware | 2026-10-19 |
| 13 | Portable display power | LiPo, always listening | Always current; ~6 days per charge accepted | 2026-10-19 |
| 14 | Logger role | Role-specific (MAX31865 inside sauna logger) | MAX31865 needs SPI, which will not fit 3 pins | 2026-10-19 |
| 15 | Sauna probe mounting | Sheath-diameter hole drilled through the wall from outside; whole sheath proud of the inside face, lead in the bore | Only the metal sheath is in the heat; works for any wall thickness | 2026-10-19 |
| 16 | Charging access | Panel-mount 2-wire USB-C to the 5V pin | Charge without opening the case; flashing still via on-board USB | 2026-10-19 |
| 17 | Board wiring | **Superseded by 20.** Loggers and display wired directly to pads, no headers; terminal gets headers and doubles as the bench board | Dupont joints loosen and corrode in damp, heat-cycled boxes; lower stack | 2026-10-22 |
| 18 | M8 connection | M8 cable hardwired to each logger, through a gland or grommet; no panel socket | The cable on hand has the M8 connector moulded on; loggers stay detachable at the connector. One fewer sealed panel part | 2026-10-25 |
| 19 | Logger wall mount | Case slides down onto a hidden dovetail bracket, flush to the wall; gravity holds it down | A French cleat left a gap behind the case, printed badly (the hook starts in mid air) and could slide sideways; this lifts off by hand to charge. Magnets to resist knocks were tried and dropped as unnecessary | 2026-10-25 |
| 20 | Board wiring | **Narrowed by 29:** the display has no carrier. Loggers and display: the Heltec plugs into two female 1 × 18 sockets on a perfboard carrier, and everything external is wired to the carrier ([11](11-perfboard-layouts.md)). Terminal unchanged. Supersedes 17 | The sauna logger was built this way. Nothing is soldered to the Heltec, so it unplugs, and the button unplugs at its JST-XH socket. For damp contacts, the risk 17 avoided: gold-plated sockets and the silica gel pouch ([11](11-perfboard-layouts.md#fit-and-risks-to-check)) | 2026-10-25 |

| 21 | Portable display operation | Three states: On (bright), Dim (same screen, low brightness, still listening) and Off (deep sleep, not listening). Dims 30 s after a press; switches off on a 3 s hold, after 10 min with no logger on, or on a flat battery. PRG and the carrier button do the same thing. Narrows 13: always listening only while on | Readable at a glance while a session runs, without burning the battery when nothing is on | 2026-10-26 |
| 22 | Portable display screen | Always both loggers: name, temperature, logger battery, last update. "--" when there is no current value. No readiness text | Simple and the same every time; the age shows how fresh each reading is | 2026-10-26 |
| 23 | Hub records history | The central terminal becomes the **hub**. It keeps every frame and a summary of each session on its own flash, and serves a status page on the LAN with charts, recent sessions and a CSV download. No cloud or server. Supersedes 9 | Battery trends, how long the sauna and tub take to heat, and missed frames are worth seeing; 1.5 MB on the board holds months | 2026-10-31 |
| 24 | Portable display broadcasts | While on, the display sends its own battery as node 3 (no temperature): at power-up, every 5 min, and as it switches off. Protocol stays version 1 | So the hub can track its battery; 0.2 s on air every 5 min costs almost nothing | 2026-10-31 |
| 25 | Hub web access | Status page open to the LAN; settings behind the admin password (user `admin`). The hub's own captive portal, not WiFiManager, puts Wi-Fi on the same settings page | Anyone at home can check the page; setup and settings are one page, and LoRa keeps running during setup | 2026-10-31 |
| 26 | Hot tub logger case | Its own size from the same source: 107 × 70 × 34.75 mm, carrier turned 180°, LiPo on end beside it, M3 heat-set inserts in the lid. Same style, bracket, antenna washer and pane as the sauna ([13](13-hot-tub-logger-case.md)) | With no breakout, the lid can sit just above the OLED and the case can be smaller; a copy of the sauna shell would keep limits this logger does not have | 2026-11-04 |
| 27 | Sauna carrier PCB | **Superseded by 28 before ordering.** A printed board replaces the sauna perfboard and MAX31865 breakout: chip on the board, fixed 3-wire, screw terminals for the M8 cable and panel USB-C, Schottky diode on the charge input. Same 70 × 30 outline, corner holes and socket positions ([14](14-sauna-carrier-pcb.md)) | Owner chose a full redesign. No jumpers to get wrong, and a broken probe lead is reported. Shrinking would save only about 7 mm and rule out the printed case | 2026-11-09 |
| 28 | One carrier PCB for all battery units | **Narrowed by 29:** the display has no carrier, so the board serves the two loggers. One 60 × 40 board for the sauna logger, hot tub logger and portable display; the parts fitted set the job. JLCPCB assembles the sauna parts on 2 of 5 boards, the rest stay bare ([15](15-logger-carrier-pcb.md)) | One design and one quote cover all three units at about the price of the sauna board alone. Owner accepted new cases | 2026-11-09 |
| 29 | Portable display case | A desk wedge, 58.6 × 48 × 51.5 mm, front leaning back 20°. No carrier: the bare Heltec (no headers) is held in the lid by its pin-pad edges, between a fixed ledge and a bolted clamp (snap hooks until 2026-12-28; they held it poorly), and the button's wires are soldered to J3-18 and J3-1. Charges and flashes through the Heltec's own USB-C, by a slot in the side wall with a captive TPU cover, so no panel USB-C. Whip on an SMA bulkhead through the top; button on top ([16](16-portable-display-case.md)). Narrows 20 and 28 to the loggers | Owner's choices. Readable across a room; firmware can be reflashed with the case shut while the screen layout is still being chosen; a button on top presses into the table instead of tipping the case. Without the carrier the case loses about 38 % of its volume (first drawn with one at 66.5 × 66 × 53); indoors, the damp that ruled out soldering to the Heltec (17) does not apply | 2026-12-20 |
| 30 | Hub case | The portable display's desk wedge without the LiPo and button, 58.6 × 48 × 47 mm, from the same source and with the same clamp. Bare Heltec, no headers. Powered through the Heltec's own USB-C, permanently plugged in; no battery. Whip through the top. A push-pin in the lid presses PRG to wake the screen ([17](17-hub-case.md)) | Owner's choices. Reuses a Heltec mounting that is already built and working | 2026-12-29 |
| 31 | Hub updates over Wi-Fi | Upload on the settings page, or without the password for 10 min after a double press of PRG or a button on the settings page | Owner's choice: the hub stays where it is plugged in, and someone else can run an update without being given the password | 2026-12-31 |

## Open

| Question | Notes |
| --- | --- |
| MAX31865 reference resistor | Must be 430 Ω for PT100 |
| Board revisions in hand | Mark hard to read (V3.1 or V3.4?). Settle with `firmware/tools/battery_sense_test`; only the GPIO 37 enable level matters |
| Button LED ring | If present, check voltage rating; GPIO 47 reserved |
| PT100 sheath diameter | Sets the drill size for the sauna wall |

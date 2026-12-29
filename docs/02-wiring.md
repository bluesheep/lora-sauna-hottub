# 02 Wiring

[← Hardware](01-hardware.md) · [README](../README.md) · [Next: Radio →](03-radio.md)

External parts use GPIO 2–7. These are on the header pads, RTC-capable (needed for button wake from deep sleep) and clear of the radio, OLED and USB.

> **Check before soldering.** This is how the working units are wired, on V3.2 boards. If yours is another version, compare it with Heltec's pinout for that version.

**How to read this page:** J2 and J3 are the board's two rows of pins, and pin 1 of both is at the USB-C end. So J3-18 is the 18th pin of row J3. "Ve" on the board is Vext, a 3.3 V supply the firmware can switch off.

## Fixed on-board pins (do not reuse)

| Function | GPIO |
| --- | --- |
| SX1262 NSS, SCK, MOSI, MISO | 8, 9, 10, 11 |
| SX1262 RST, BUSY, DIO1 | 12, 13, 14 |
| OLED SDA, SCL, RST | 17, 18, 21 |
| Vext switch (LOW = switched 3.3 V rail on) | 36 |
| Battery voltage read (390 kΩ / 100 kΩ divider, ×4.9) | 1 |
| ADC_Ctrl, battery divider enable | 37 |
| White LED | 35 |
| PRG button, strapping pin | 0 |
| USB D− / D+ | 19, 20 |

## External connections

| Signal | GPIO | Header pin | Unit | Notes |
| --- | --- | --- | --- | --- |
| Button (other side to GND) | 7 | J3-18 | All except hub | Internal RTC pull-up; ext0 wake on LOW |
| DS18B20 DQ | 5 | J3-16 | Hot tub logger | 4.7 kΩ pull-up to **Vext** |
| DS18B20 VDD | Vext | J2-3 or J2-4 ("Ve") | Hot tub logger | Unpowered in deep sleep |
| MAX31865 CS | 4 | J3-15 | Sauna logger | Second SPI bus, not shared with the radio |
| MAX31865 SCK | 6 | J3-17 | Sauna logger | |
| MAX31865 SDI (MOSI) | 5 | J3-16 | Sauna logger | |
| MAX31865 SDO (MISO) | 2 | J3-13 | Sauna logger | |
| MAX31865 VIN | Vext | J2-3 or J2-4 ("Ve") | Sauna logger | Breakout accepts 3.3 V |
| GND | — | J3-1 or J2-1 | All | |
| Panel USB-C red (5 V) | — | J2-2 ("5V") | Loggers | Charge only; feeds the same rail as the on-board USB-C. The display uses the on-board USB-C instead ([decision 29](10-design-decisions.md)) |
| Panel USB-C black (GND) | — | J2-1 | Loggers | |
| Button LED ring (optional) | 47 | J2-13 | Any | Series resistor sized for 3.3 V; check LED rating |

Never connect a charger to the panel USB-C and the on-board USB-C at the same time.

Do not power sensors from the 3V3 pins (J3-2, J3-3): they stay live in deep sleep. GPIO 8–14 (radio) and 17/18 (OLED I2C) are not on the headers; GPIO 0, 3, 45 and 46 are strapping pins and are left alone.

### Battery voltage

`V_batt = ADC_volts × 4.9 × calibration`

- V3 / V3.1: drive GPIO 37 **LOW** to connect the divider.
- V3.2: drive GPIO 37 **HIGH**.
- Revision mark unreadable: run [`firmware/tools/battery_sense_test`](../firmware/tools/battery_sense_test/), which tries both levels and reports which works.

Release GPIO 37 after reading so the divider draws nothing in sleep. Calibrate each board against a multimeter.

## Wiring method

Each battery unit has a perfboard **carrier** ([11 Perfboard layouts](11-perfboard-layouts.md), [decision 20](10-design-decisions.md)). The Heltec plugs into two female 1 × 18 sockets on it, and everything external is wired to the carrier, never to the Heltec. This replaces wiring straight to the pads (decision 17). Damp contacts are the cost: see [11](11-perfboard-layouts.md#fit-and-risks-to-check).

| Unit | Method |
| --- | --- |
| Sauna logger | Heltec on the carrier's sockets; MAX31865 breakout, button socket and panel USB-C wired to the carrier. Built this way |
| Hot tub logger | Same, with the pull-up in place of the breakout. Built, with the M8 cable on a 3-pin JST-XH ([as built](11-perfboard-layouts.md#hot-tub-logger-40--60-mm)) |
| Portable display | No carrier ([decision 29](10-design-decisions.md)): bare Heltec, no headers, clamped into the case lid. Button wires soldered into J3-18 (GPIO 7) and J3-1 (GND). Charges through the Heltec's own USB-C |
| Hub | Bare Heltec, no headers, clamped into its case lid ([decision 30](10-design-decisions.md)). No wiring: USB power and the antenna pigtail only |

- **Wire:** 26–28 AWG silicone-insulated, which stays flexible and tolerates heat. Leave a little slack.
- **Strain relief:** tack each bundle to the board with silicone or hot glue close to the pads.
- **Carrier board:** the DS18B20 pull-up or the MAX31865 breakout sits on the carrier next to the M8 cable entry. Wires run on the solder side to the socket tails; wire lists are in [11](11-perfboard-layouts.md#wire-list).
- **Button:** on a 2-pin JST-XH socket on the carrier, so it unplugs. The Heltec unplugs from its sockets, so nothing needs desoldering to remove it.
- **Bench prototyping:** use female jumper leads on the bench board; the Heltec V3 is too wide to sit comfortably on a breadboard.
- **OLED:** keep the soldering iron well clear of the display's ribbon cable.

## M8 sensor connector

Each logger has a short M8 3-pin cable hardwired to its carrier board and leaving the case through a gland or grommet (no panel socket). The connector on its free end mates with the plug on each permanently mounted sensor. Pin numbers follow the standard M8 3-pin layout (pins 1, 3, 4).

| M8 pin (usual wire colour) | Hot tub logger | Sauna logger |
| --- | --- | --- |
| 1 (brown) | DS18B20 VDD → Vext | PT100 red (paired end) |
| 4 (black) | DS18B20 DQ → GPIO 5 | PT100 red (paired end) |
| 3 (blue) | DS18B20 GND | PT100 blue (single end) |

DS18B20 probe colours vary by supplier (often red = VDD, yellow or white = DQ, black = GND). Confirm against the probe's listing.

**Go by function, not colour.** Cable colours differ between suppliers too. The cables used here turned out to be red, yellow and black, not brown, blue and black: see [the hot tub](11-perfboard-layouts.md#hot-tub-logger-40--60-mm) and [the sauna](#pt100-and-max31865-sauna) as built. Before connecting anything, use a multimeter to find which core goes to which pin.

The two loggers are **not interchangeable**: the MAX31865 lives inside the sauna logger because SPI needs more than 3 wires. Colour-code the cases. Cross-plugging does no damage but gives garbage. The firmware detects it and shows "wrong sensor".

## DS18B20 (hot tub)

- 3-wire mode only; do not use parasite power on a 5 m lead.
- Pull-up goes between DQ and Vext, not 3V3, so nothing is powered in sleep.
- If reads return 85 °C (power-on value) or fail CRC, reduce the pull-up to 3.3 kΩ, then 2.2 kΩ.

## PT100 and MAX31865 (sauna)

- Set the breakout's jumpers for **3-wire**, then wire the three M8 pins to the RTD terminals following the breakout's own 3-wire diagram.
- Keep the paired (same-colour) leads on M8 pins 1 and 4 so their resistances match through the connector. That is what lets 3-wire cancel lead resistance.
- If the probe's outer braid is metal, keep it off all three leads. Leave it unconnected or tie it to GND at the logger end only.

**Purple MAX31865 breakout (the one built).** Only the middle two terminals are labelled. Viewed with the terminals at the top, the order is the mirror of Adafruit's:

| Terminal (left to right) | F− | RTD− | RTD+ | F+ |
| --- | --- | --- | --- | --- |
| Wire | empty | blue (M8 pin 3) | red (M8 pin 4) | red (M8 pin 1) |

3-wire jumpers: bridge **2/3 Wire**, leave **2 Wire** open, and on **24 | 3** cut the factory trace from "24" to the centre pad before bridging centre to "3". Meter it: "24" to "3" must read open. With the trace left in, the chip reads 0 Ω with fault 0x18 (FORCE− open).

**As built (bench photo, 2026-10-25).** The M8 cable's three cores are **red, yellow and black**, not red, red and blue. With the terminals at the bottom of the photo, left to right: red, yellow, black, fourth terminal empty. Mirrored to the table above, that is F+ = red, RTD+ = yellow, RTD− = black, F− empty. So red and yellow are the pair and black is the single; which M8 pin each core lands on is not yet confirmed.

**Meter check before cutting the spade terminals off:**

| Between | Expect |
| --- | --- |
| Red and red | Under 1 Ω (lead resistance only) |
| Either red and blue | About 108 Ω at 20 °C |

A PT100 changes about 0.385 Ω per °C, so every 0.39 Ω of uncompensated resistance is about 1 °C of error.

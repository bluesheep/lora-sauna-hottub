# 00 Start here

[← README](../README.md) · [Next: Hardware →](01-hardware.md)

New to the project? This page explains what the pieces are, what you need, and how to see it working with two boards and no soldering. Then it points you at the right guide.

## The four units

Every unit is the same small board, a Heltec WiFi LoRa 32 V3. It has a processor, a long-range radio, a screen and a battery charger. What differs is the firmware you put on it and what you connect to it.

| Unit | What it does | What you add to the board |
| --- | --- | --- |
| **Hot tub logger** | Measures the water and broadcasts it once a minute | Water probe, button, battery, case |
| **Sauna logger** | Measures the air and broadcasts it once a minute | High-temperature probe with its converter board, button, battery, case |
| **Hub** | Receives everything, keeps the history, runs a web page and sends Telegram alerts | USB power, case |
| **Portable display** | Receives everything and shows it on a small screen you can carry | Button, battery, case |

The loggers only talk and the hub only listens, so there is nothing to pair. Any number of hubs and displays can listen at once.

## You don't need all of it

| If you want | Build |
| --- | --- |
| A hot tub reading on your phone | Hot tub logger + hub |
| A sauna reading on your phone | Sauna logger + hub |
| A reading in your hand, with no Wi-Fi | Either logger + portable display |

The hot tub logger is the easier first logger: its probe needs one resistor, where the sauna's needs a converter board. The hub is the easiest unit of all, because it has no wiring.

## Try it first: two boards, no soldering

This proves the radio, your computer setup and the web page before you buy anything else. One board pretends to be the hot tub logger, the other is a real hub.

**You need:** two Heltec V3 boards (863–928 MHz version, marked HTIT-WB32LAF) with their antennas, and a USB-C data cable.

1. Fit an antenna to both boards. **Never power a board that transmits without its antenna:** it can damage the radio.
2. Install [PlatformIO](https://platformio.org) and download this repository.
3. Plug in the first board. From the `firmware` folder, run:

   ```bash
   pio run -e lora_tx -t upload
   ```

4. Move that board to a USB charger. It now sends a pretend hot tub reading every 5 s, using its own chip temperature.
5. Plug in the second board and run:

   ```bash
   pio run -e hub -t upload
   ```

6. On your phone, join the Wi-Fi network `LoRa-Hub-Setup`. The settings page opens. Enter your Wi-Fi details, choose an admin password and press **Save**.
7. Put your phone back on your own Wi-Fi and open `http://lora-hub.local`.

**It works when:** the page shows a Hot tub card with a temperature that keeps updating. If it doesn't, see [Troubleshooting](19-troubleshooting.md).

## What the full build takes

| Skill | Where you need it |
| --- | --- |
| Soldering through-hole parts and wires | Both loggers; two wires on the display; none on the hub |
| Using a multimeter for continuity, resistance and voltage | Both loggers, and checking battery polarity |
| 3D printing in ASA or PETG, plus TPU for the seals | The cases |
| Running a few commands | Putting firmware on the boards |

You don't need to write any code.

## Where to go next

| I want to | Read |
| --- | --- |
| Buy the parts | [01 Hardware](01-hardware.md) |
| Build it, step by step | [08 Build guide](08-build-guide.md) |
| Know what could hurt me or the kit | [09 Safety](09-safety.md) |
| Put firmware on a board | [Firmware README](../firmware/README.md) |
| Print the cases | [Enclosures README](../hardware/enclosures/README.md) |
| Use it day to day | [18 Using it](18-using-it.md) |
| Fix something | [19 Troubleshooting](19-troubleshooting.md) |
| Understand why it is made this way | [10 Design decisions](10-design-decisions.md) |

Docs 12 to 17 are design records: detailed notes on each case and circuit board. You only need them to change a design.

## Words used in these docs

| Word | Meaning |
| --- | --- |
| **LoRa** | A slow, long-range, low-power radio method. Used here directly between boards, with no LoRaWAN network or subscription |
| **Session** | The 12 hours of readings that one button press starts |
| **Parked** | A logger that is off: in deep sleep, waiting for a press |
| **Frame** | One 16-byte radio message |
| **Node** | A unit's number in those messages: 1 hot tub, 2 sauna, 3 portable display |
| **Heltec** | The Heltec WiFi LoRa 32 V3 board |
| **OLED** | The board's small screen |
| **PRG** and **RST** | The two small buttons on the Heltec: program and reset |
| **GPIO** | A numbered connection on the processor. J2 and J3 are the board's two rows of pins, so J3-18 is pin 18 of row J3 |
| **Vext** (marked **Ve**) | A 3.3 V supply the firmware can switch off to save power |
| **DS18B20** | The hot tub's digital temperature probe |
| **PT100** | The sauna's probe. Its resistance changes with temperature |
| **MAX31865** | The converter board that reads a PT100 |
| **Carrier** | The board a logger's Heltec plugs into, which everything else is wired to |
| **M8** | The small round waterproof connector between a logger and its probe |
| **LiPo** | The rechargeable battery |
| **Environment** | PlatformIO's word for one build of the firmware, such as `hub` or `display` |
| **EST** | In the case files: a size estimated from a photo. Measure your own part |

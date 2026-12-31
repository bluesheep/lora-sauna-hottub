# LoRa hot tub and sauna temperature loggers

Battery-powered LoRa loggers that report hot tub water temperature and sauna air temperature to a hub, which keeps the history, serves a status page and sends Telegram alerts, and to a portable display. Built on Heltec WiFi LoRa 32 V3 boards (ESP32-S3 + SX1262).

![Hub case](docs/img/hub-case-views.png)

> **Status:** a personal project, shared as it stands. All four units are built and run this firmware. The display and hub cases are printed and in use. The two logger cases are designed and partly test-printed. The carrier PCB is designed but not ordered or tested. Power figures are estimates. See the [changelog](CHANGELOG.md).

## Features

- **Two sensor types:** DS18B20 for water (5 m lead), PT100 through a MAX31865 for sauna air.
- **Push-button sessions:** one press starts 12 hours of readings, one every 60 s. The logger then deep-sleeps until pressed again.
- **Detachable loggers:** the sensors stay in place. Loggers plug in through M8 3-pin connectors and come indoors to charge.
- **One-way broadcast:** LoRa point-to-point on 869.525 MHz (UK/EU). No pairing, and any number of receivers can listen.
- **Hub with history:** every reading is kept on the board. A status page on your network predicts when the sauna and hot tub will be ready, and has charts, recent sessions and a CSV download. No cloud or server.
- **Telegram alerts:** ready (hot tub 40 °C, sauna 80 °C, both adjustable), logger on or off, low battery.
- **Nothing secret in the code:** Wi-Fi, admin password and bot token are entered on the hub's own settings page.
- **3D-printed cases** with OpenSCAD source and STLs.

## How it works

```mermaid
flowchart LR
    HP["Hot tub probe<br/>DS18B20, 5 m lead"] -- M8 --> HL["Hot tub logger<br/>Heltec V3 + LiPo"]
    SP["Sauna probe<br/>PT100, 3-wire"] -- M8 --> SL["Sauna logger<br/>Heltec V3 + MAX31865 + LiPo"]
    HL -. "LoRa 869.525 MHz" .-> T["Hub<br/>Heltec V3, USB powered"]
    HL -.-> D["Portable display<br/>Heltec V3 + LiPo"]
    SL -.-> T
    SL -.-> D
    D -. "its own battery level" .-> T
    T -- "Wi-Fi, HTTPS" --> TG["Telegram<br/>alerts to your phone"]
    T -- "Wi-Fi" --> W["Status page<br/>on your network"]
```

1. Press the button on a logger. It transmits a 16-byte reading every 60 s for 12 hours.
2. The hub and the portable display both receive every broadcast.
3. After 12 hours, or a 3-second press, the logger sends a final "session ending" packet and parks in deep sleep.

## Hardware at a glance

| Unit | Board | Sensor | Power |
| --- | --- | --- | --- |
| Hot tub logger | Heltec WiFi LoRa 32 V3 | DS18B20 waterproof probe, 5 m | 1000 mAh LiPo |
| Sauna logger | Heltec WiFi LoRa 32 V3 | PT100 3-wire + MAX31865 breakout | 1000 mAh LiPo |
| Hub | Heltec WiFi LoRa 32 V3 | None | USB |
| Portable display | Heltec WiFi LoRa 32 V3 | None | 1000 mAh LiPo |

Full bill of materials: [docs/01-hardware.md](docs/01-hardware.md).

## Getting started

**Read [Start here](docs/00-start-here.md).** It explains the pieces, tells you which ones you need, and gets two boards talking with no soldering.

| Then | Go to |
| --- | --- |
| Build it | [Build guide](docs/08-build-guide.md): 14 steps, each with a "done when" check |
| Stay safe | [Safety](docs/09-safety.md): this puts LiPo batteries near heat and water |
| Put firmware on a board | [Firmware README](firmware/README.md), including the settings to check for your own boards |
| Print the cases or order boards | [Hardware README](hardware/README.md) |
| Use it | [Using it](docs/18-using-it.md) |
| Fix it | [Troubleshooting](docs/19-troubleshooting.md) |

## Documentation

| Doc | Covers |
| --- | --- |
| [00 Start here](docs/00-start-here.md) | What the pieces are, what you need, a first test, and a glossary |
| [01 Hardware](docs/01-hardware.md) | Bill of materials, part notes |
| [02 Wiring](docs/02-wiring.md) | Pin allocation, M8 connector pinout, sensor wiring and checks |
| [03 Radio](docs/03-radio.md) | Frequency, LoRa parameters, airtime and duty cycle |
| [04 Protocol](docs/04-protocol.md) | 16-byte packet format, C struct, Python decoder |
| [05 Firmware](docs/05-firmware.md) | Session state machine, hub, alerts, settings page, display |
| [06 Power](docs/06-power.md) | Power budget and battery life estimates |
| [07 Enclosures](docs/07-enclosures.md) | Case requirements, sealing, mounting |
| [08 Build guide](docs/08-build-guide.md) | Step-by-step build and commissioning |
| [09 Safety](docs/09-safety.md) | LiPo, sauna, hot tub and radio considerations |
| [10 Design decisions](docs/10-design-decisions.md) | Decisions taken and questions still open |
| [11 Perfboard layouts](docs/11-perfboard-layouts.md) | Logger carrier boards, as built |
| [12 Sauna logger case](docs/12-sauna-logger-case.md) | Design record |
| [13 Hot tub logger case](docs/13-hot-tub-logger-case.md) | Design record |
| [14 Sauna logger PCB](docs/14-sauna-carrier-pcb.md) | First PCB design, superseded by 15 |
| [15 Logger carrier PCB](docs/15-logger-carrier-pcb.md) | One board for both loggers, not yet ordered |
| [16 Portable display case](docs/16-portable-display-case.md) | Design record |
| [17 Hub case](docs/17-hub-case.md) | Design record |
| [18 Using it](docs/18-using-it.md) | Buttons, screens, web page, alerts, charging |
| [19 Troubleshooting](docs/19-troubleshooting.md) | Symptoms and fixes |

## Repository layout

```
.
├── docs/                  Design and build documentation
├── firmware/              PlatformIO project
│   ├── common/            Packet definition and radio settings
│   ├── logger/            Hot tub and sauna loggers
│   ├── hub/               Hub: history, web pages, Telegram
│   ├── receiver/          Portable display
│   └── tools/             Bench tests and screen previews
└── hardware/
    ├── enclosures/        OpenSCAD sources and STLs
    ├── pcb/               KiCad projects and JLCPCB order files
    └── perfboard/         Carrier board layouts
```

## Regional note

869.525 MHz and the duty-cycle figures apply to the UK (Ofcom IR2030) and EU (ETSI EN 300 220) short-range device bands. Elsewhere, use the right variant of the board and your local band plan. See [docs/03-radio.md](docs/03-radio.md).

## Licence

- **Firmware and scripts** (`firmware/`, and every `.py` file): [MIT](LICENSE).
- **Hardware designs and documentation** (everything else): [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/).

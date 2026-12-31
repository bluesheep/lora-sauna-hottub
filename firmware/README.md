# Firmware

One PlatformIO project with a build, called an *environment*, for each unit. You choose which unit a board becomes by choosing the environment you upload.

| Unit | Environment |
| --- | --- |
| Hot tub logger | `logger_hottub` |
| Sauna logger | `logger_sauna` |
| Hub | `hub` |
| Portable display | `display` |

What each one does, in detail: [docs/05-firmware.md](../docs/05-firmware.md).

## Put firmware on a board

You need a USB-C cable that carries data, and [PlatformIO](https://platformio.org): either its command line, or its extension for VS Code. The commands below use the command line. In VS Code, open this folder and pick the same environments from the PlatformIO panel.

1. **Fit the antenna.** The boards transmit, and doing that without an antenna can damage the radio.
2. Plug in one board.
3. From this folder, build and upload. For example, for the hub:

   ```bash
   pio run -e hub -t upload
   ```

4. Watch what it says:

   ```bash
   pio device monitor
   ```

The first build downloads the compiler and libraries, so it takes longer than later ones. If the upload can't connect, hold **PRG**, tap **RST**, release **PRG**, and try again. More fixes: [Troubleshooting](../docs/19-troubleshooting.md#putting-firmware-on-a-board).

After that first upload, the hub can be updated [over Wi-Fi](../docs/18-using-it.md#updating-the-hub).

## Set it up for your boards

Do this before you upload to the loggers and the display. The hub doesn't need it.

**1. Board version.** Heltec changed how the battery voltage is read on V3.2. `platformio.ini` is set for V3.2. To check yours, connect a LiPo and then USB, and run:

```bash
pio run -e battery_sense_test -t upload
```

```bash
pio device monitor
```

| It says | Do |
| --- | --- |
| `enable HIGH: use -D HELTEC_V32` | Nothing: this is how the project is set |
| `enable LOW: no flag (V3 / V3.1)` | Delete `-D HELTEC_V32` from that unit's `build_flags` in `platformio.ini` |
| `neither plausible` | Check the LiPo is connected |

**2. Other settings.** All are optional, and go in a unit's `build_flags` in `platformio.ini`.

| Flag | Use |
| --- | --- |
| `-D OLED_FLIP` | Turns the screen 180°. Set for the hot tub logger, hub and display, whose cases hold the board the other way up |
| `-D READY_C=40` | The temperature at which a logger's own screen says "Ready". The sauna uses 80 if you don't set it. The hub's alert temperatures are separate, on its settings page |
| `-D BATT_CAL=1.02` | Battery correction for one board: multimeter voltage divided by reported voltage |

**3. Your country.** The radio is set for the UK and EU in [`common/radio_config.h`](common/radio_config.h). Elsewhere, read [03 Radio](../docs/03-radio.md) first. Every unit must have the same settings.

**4. Your hot tub probe.** [`logger/sensor_ds18b20.cpp`](logger/sensor_ds18b20.cpp) adds 3.5 °C for one particular probe that reads low, matched by its serial number. Yours is not affected. If yours needs a correction, put its ROM ID and offset in `CAL_ROM` and `CAL_OFFSET_cC`; the logger prints the ROM ID on the serial monitor.

## What is in this folder

```
firmware/
├── platformio.ini     The environments, their flags and the library versions
├── common/            Shared by every unit: the radio message and radio settings
├── logger/            Both loggers. main.cpp, plus one driver for each sensor
├── hub/               History, predictions, web pages, Wi-Fi setup, updates and Telegram
├── receiver/          Portable display. screen.cpp also draws the hub's screen
└── tools/             Bench tests and previews
```

If you want to read the code, start with [`common/lora_frame.h`](common/lora_frame.h), the message that ties the units together. Then read [`logger/main.cpp`](logger/main.cpp).

The bench tests and previews have their own page: [tools](tools/README.md).

## Library versions

The versions in `platformio.ini` are pinned to the ones tested on the real boards. RadioLib 8 changed its functions, so this code does not build with it.

## Secrets

Nothing secret is in the code. You type your Wi-Fi details and Telegram token into the hub's settings page, and they are stored on the hub. Never commit them.

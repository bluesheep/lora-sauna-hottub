# 05 Firmware

[← Protocol](04-protocol.md) · [README](../README.md) · [Next: Power →](06-power.md)

This page is the detailed specification. To put firmware on a board, see the [Firmware README](../firmware/README.md); for day-to-day use, see [Using it](18-using-it.md).

One PlatformIO project (Arduino framework) with four build environments. Loggers spend almost all their time in deep sleep; the hub only receives, and the display mostly receives.

> **Status:** both loggers (`firmware/logger/`), the portable display (`firmware/receiver/display.cpp`) and the hub (`firmware/hub/`) are written. This document is the specification the code follows.

## Build environments and flags

| Environment | Flags | Unit |
| --- | --- | --- |
| `logger_hottub` | `-D LOGGER_HOTTUB -D HELTEC_V32 -D READY_C=40 -D OLED_FLIP` | Hot tub logger |
| `logger_sauna` | `-D LOGGER_SAUNA -D HELTEC_V32` | Sauna logger |
| `hub` | `-D ROLE_HUB -D OLED_FLIP` | Hub |
| `display` | `-D ROLE_DISPLAY -D HELTEC_V32 -D OLED_FLIP` | Portable display |

The logger flags are `LOGGER_*` because `NODE_HOTTUB` and `NODE_SAUNA` are already the node-ID enum in `common/lora_frame.h`. `-D HELTEC_V32` is for V3.2 boards (battery-sense enable is active-high): delete it for V3 and V3.1. See [02 Wiring](02-wiring.md).

## Libraries

| Library | Used by | Purpose |
| --- | --- | --- |
| RadioLib | All | SX1262 driver |
| OneWire, DallasTemperature | Hot tub logger | DS18B20 |
| Adafruit MAX31865 | Sauna logger | RTD converter |
| U8g2 | All | OLED |
| WebServer, DNSServer, ESPmDNS, Preferences, LittleFS (ESP32 core) | Hub | Pages, captive portal, `lora-hub.local`, settings, history |
| HTTPClient, NetworkClientSecure (ESP32 core) | Hub | Telegram Bot API over HTTPS |

## Logger

### Session state machine

```mermaid
stateDiagram-v2
    [*] --> Parked: power-up
    Parked --> Session: button press
    Session --> Session: short press (show status 30 s)
    Session --> Parked: 12 h elapsed
    Session --> Parked: long press (3 s)
    Session --> Parked: battery below 3.30 V
```

| Trigger | Result |
| --- | --- |
| Power-up | Parked: deep sleep, timer wake disabled, button wake only |
| Press while parked | Start a session: transmit every 60 s for 12 h; OLED shows first reading for 30 s |
| Short press in session | OLED shows a fresh reading for 30 s: big temperature, how long the session has been on, a battery icon, and one plain line ("Ready", "Ready in about 15 min", "Cooling down", "Check sensor cable"). Does **not** extend the session |
| Long press (3 s) in session | Send a session-ending packet, then park. Use before unplugging |
| 12 h elapsed | Send a session-ending packet, then park |
| Battery below 3.40 V | Low-battery flag set in every packet |
| Battery below 3.30 V | Session-ending packet with low-battery flag, then park |

Session end time, `seq` and mode are kept in `RTC_DATA_ATTR` variables so they survive deep sleep.

Both loggers share `logger/main.cpp` and differ only in their sensor driver and build flags.

Implementation notes:

- Times run on the ESP32 RTC clock, which keeps counting through deep sleep. Its internal oscillator can drift a few percent, so a "12 h" session may end some minutes early or late.
- `FLAG_USB_POWER` is set only when the battery divider reads below 2.5 V, meaning no LiPo is fitted. With a LiPo and USB both connected, the logger reports the battery as normal.
- The hot tub build sets `OLED_FLIP`, which turns the screen 180° because its case mounts the carrier the other way up (decision 26).
- "Ready" uses `READY_C` (default 80 °C, 40 °C on the hot tub, set as a build flag), separate from the hub's threshold setting: keep the two in step. On the sauna, the time estimate comes from the warming rate over the last 6 readings. A hot tub warms too slowly for that, so its plain line is "Ready" or "Not ready yet".
- A MAX31865 fault sends `temp_cC = -32768` with flag bit 1 and the fault register in `fault`. A reading outside 80–160 Ω sends no temperature with flag bit 2.
- The DS18B20 driver waits a fixed 375 ms instead of polling for "done": the probe on hand reports done after about 2 ms, so a polled read returns the previous value, or the 85 °C power-on value on a fresh wake. The 11-bit setting goes to the probe's RAM on every wake, never its EEPROM, to avoid wear.
- The probe on hand reads low, possibly because it is not genuine: about -2.7 °C in melting ice and -3.9 °C at 60 °C. The driver adds 3.5 °C for that ROM ID only (`CAL_ROM`), which is right near 40 °C. A replacement probe reports uncorrected until it is checked.
- A probe that answers but gives no valid temperature sends `temp_cC = -32768` with flag bit 1 and `fault = 1`. No probe on the bus sends flag bit 1 with `fault = 0`.

### Wake cycle (every 60 s in a session)

1. Wake on timer or button (ext0, GPIO 7).
2. Vext on (GPIO 36 LOW); wait ~10 ms.
3. Read sensor: DS18B20 at 11-bit (375 ms), or MAX31865 one-shot with bias on only during conversion. Check for faults and wrong sensor.
4. Read battery: enable divider (GPIO 37), average 8 samples on GPIO 1, ×4.9, apply calibration.
5. Build the frame ([04 Protocol](04-protocol.md)), transmit, put the SX1262 to sleep.
6. Vext off, release GPIO 37, OLED off unless its 30 s timeout is running; deep sleep.

### Wrong-sensor check

On each reading, the hot tub logger expects a DS18B20 ROM ID (family 0x28) on the bus; the sauna logger expects a clean MAX31865 fault register and a plausible resistance (80–160 Ω). Failure shows "wrong sensor" on the OLED and sets flag bit 2.

On the hot tub, another device family or a DQ line that cannot be pulled low (a PT100's low-ohm pair ties DQ to Vext) counts as the wrong sensor. Nothing answering on a healthy line is a cable fault instead: "Check sensor cable" and flag bit 1, because an unplugged lead is far more likely.

## Hub

USB powered, radio always receiving, joined to the home Wi-Fi. Formerly called the central terminal. Code in `firmware/hub/`; decisions 23–25.

| File | Does |
| --- | --- |
| `main.cpp` | Radio, sessions, alerts, OLED |
| `history.cpp` | Readings and sessions on LittleFS |
| `predict.cpp` | When a logger will reach its ready temperature |
| `resume.cpp` | Rebuilds a running session after a restart |
| `telegram.cpp` | Alert queue and Bot API calls |
| `net.cpp` | Wi-Fi, setup network and captive portal, NTP, mDNS |
| `web.cpp`, `pages.h` | Status and settings pages, JSON API |
| `settings.cpp` | Settings in NVS |

### What it records

- **Every frame** from every unit: time, temperature, battery, flags, RSSI and SNR, 12 bytes each, one file per day on the 1.5 MB LittleFS partition. A logger running 12 h a day adds about 9 KB a day. Past 85% full, the oldest days are deleted.
- **Each finished logger session:** start and end, start and peak temperature, when it first reached the ready temperature, battery at start and end, frames heard and missed.
- A session starts with the first frame after a logger was off or unheard, and ends with its session-ending frame or after 10 min with nothing heard ("went quiet").
- Nothing is recorded until NTP has set the clock (Europe/London, `GMT0BST,M3.5.0/1,M10.5.0`).
- A session carries on across a hub restart (an update or a power cut). At a logger's first frame after the clock is set, the hub rebuilds the session from its recorded readings, with no second "on" or "ready" alert. Minutes the hub was away count as missed frames. The frame's hours left tell it whether this is the same session; if the logger was restarted meanwhile, or is not heard within 10 min, the old session is filed as "went quiet". `firmware/tools/resume_test` checks this.
- For up to 2 min after starting, the hub waits for the clock before opening a session, so a logger shows "Off" until then.

### Telegram alerts

| Alert | Fires when | Example text |
| --- | --- | --- |
| Logger on | First frame from a logger after it was off or unheard | `Sauna logger on: 21.4 °C` |
| Ready | Temperature reaches the logger's threshold | `Hot tub ready: 40.1 °C` |
| Logger off | Session-ending frame | `Hot tub logger off: 39.2 °C` |
| Low battery | First low-battery flag while on, loggers and portable display | `Sauna logger battery low: 3.38 V` |

- Ready alerts re-arm only once the temperature falls 2 °C (configurable) below the threshold, so a reading hovering at the line does not spam.
- A background task sends them with the Bot API `sendMessage` over HTTPS, checked against the ESP32 core's certificate bundle, so a slow send never blocks reception. Failures retry with back-off (5 s doubling to 5 min). Bad token or chat ID (HTTP 400–409) is not retried. An alert still unsent after 30 min is dropped.

### Status page

`http://lora-hub.local`, or the address the OLED shows. Open to anyone on the LAN; refreshes itself.

- A card per logger: temperature ("--" unless heard in the last 3.5 min), Ready / Heating / Off / Quiet / Sensor fault, battery voltage and rough charge, when it switched on and hours left, when it should reach ready (below), when it reached ready and how long that took, peak, signal and the share of frames heard.
- The portable display's battery.
- Temperature and battery charts for 12 h, 24 h, 7 days or 30 days, with the ready thresholds dashed.
- The last 50 finished sessions.
- A CSV download of every reading.

### Ready prediction

"Ready about 16:40 · in 1 h 5 min", aimed at the ready temperatures on the settings page. Rounded to 5 min when more than 30 min away.

- The rate is a straight-line fit over the last 20 min. The first answer needs 8 readings over 8 min.
- A sauna slows as it heats, so its slowing is measured and carried on to the target. The hot tub's rate is taken as steady: it is too small against the probe's 0.125 °C steps to measure any slowing.
- "Working it out": too few readings, or heating still picking up speed (the newer half of the readings rising over 1.4 times as fast as the older half).
- "Not warming enough to tell": below 0.02 °C a minute (hot tub) or 0.2 (sauna), levelling off below the target, or more than 12 h away.
- A change no heater makes (over 1 °C a minute in the hot tub, 6 in the sauna) is the water being stirred or a door opening, so the fit starts again from there.
- Checked against the hot tub session of 2026-12-31, for 18 °C: from the first answer, 46 min ahead, it was 4 to 10 min early until 18 min to go, then 0 to 4. The sauna has only been checked with made-up data. `firmware/tools/predict_test` runs the checks and replays recorded sessions.

### Settings page

`http://lora-hub.local/settings`, user `admin` and the admin password. Settings live in NVS (Preferences); blank password and token fields keep what is saved.

| Setting | Default |
| --- | --- |
| Wi-Fi network and password (with a Scan button) | Set during setup |
| Admin password | Set during setup (required) |
| Telegram bot token | — |
| Telegram chat ID ("Find my chat ID" reads it from the bot's messages) | — |
| Hot tub ready temperature | 40 °C |
| Sauna ready temperature | 80 °C |
| Re-arm drop | 2 °C |
| Alerts: ready, logger on, logger off, low battery | All on |
| "Send test message" button | — |
| Firmware: "Install" a file, "Allow updates for 10 min" | — |

### Updating over Wi-Fi

An upload needs the admin password, or the 10-minute update window. Open the window with a double press of PRG or "Allow updates for 10 min" on the settings page; the OLED shows "Update on" and the time left. While it is open, anything on the Wi-Fi can install hub firmware without the password. A restart closes it.

1. Build: `pio run -e hub`.
2. Open the window, then from `firmware/`:

```bash
curl -H 'X-Hub: 1' -F firmware=@.pio/build/hub/firmware.bin http://lora-hub.local/api/update
```

3. Check that `build` in `/api/status` has changed.

- The new firmware goes to the spare app partition; the hub switches to it only once it is complete, so a dropped upload leaves the old one running. There is no automatic return from firmware that installs but does not work: that needs USB.
- Only a hub build is accepted (it looks for the text `lora-hub-firmware`), so a logger's firmware cannot go on by mistake.
- The hub restarts, which takes a few seconds. Running sessions carry on.

### Wi-Fi setup

With no network saved, or 2 min unable to join, the hub opens the open network `LoRa-Hub-Setup`. Its captive portal sends a phone straight to the settings page (`192.168.4.1/settings`). While the setup network is open the hub retries the saved network every 5 min, whenever no phone is connected to it, and closes it 2 min after joining. LoRa reception and recording carry on throughout.

### JSON API

| Path | Returns |
| --- | --- |
| `/api/status` | Clock, Wi-Fi, Telegram status, storage, and each unit's last frame, current session and ready prediction (`predict`: `ok`, `wait` or `flat`; `eta`: seconds from now), the firmware `build`, seconds left in the update window |
| `/api/history?hours=N` | `rows` of `[time, node, temp °C × 100 or null, battery mV, flags]`, at most one per unit per `step` seconds (60 s up to 24 h) |
| `POST /api/update` | Installs the uploaded firmware. Needs an `X-Hub` header, which other web sites cannot send |
| `POST /api/allow-update` | Opens the 10-minute update window. Needs the admin password and `X-Hub` |
| `/api/sessions` | The newest 50 finished sessions |
| `/history.csv` | Every reading; `?days=N` for the last N days |

### OLED

Both loggers exactly as on the portable display (`receiver/screen.cpp`). Off 5 min after the last logger message, PRG press or power-up, to spare it from burn-in. A logger message or PRG (the push-pin in the case lid) wakes it, so it stays on throughout a session. The portable display's battery reports don't count. The hub's address shows for 8 s at power-up and whenever it changes, not on a press; to see it again, unplug the hub and plug it back in. A double press opens the update window and shows its time left; a single press goes back to the loggers. During Wi-Fi setup it stays on with the setup network's name.

### Preview

`python3 tools/hub_preview/serve.py` serves both pages from `hub/pages.h` at `http://localhost:8080` with made-up data, to check a page change without flashing.

## Portable display

LiPo powered. Code in `firmware/receiver/display.cpp` (states, radio, buttons) and `screen.cpp` (the screen). Decisions 21 and 22.

```mermaid
stateDiagram-v2
    [*] --> On: power-up
    Off --> On: press
    On --> Dim: 30 s after the last press
    Dim --> On: press
    On --> Off: hold 3 s
    Dim --> Off: hold 3 s, 10 min with no logger on, battery below 3.30 V
```

| State | Screen | Radio | ESP32-S3 |
| --- | --- | --- | --- |
| On | Full brightness | Receiving; its battery to the hub every 5 min | Light sleep; wakes on DIO1, a button or the 15 s redraw |
| Dim | Same screen, lowest contrast and short pre-charge | As On | As On |
| Off | Off | Asleep | Deep sleep; wakes on either button |

- PRG (GPIO 0) and the carrier button (GPIO 7) do the same thing.
- Nothing survives Off: each logger's reading reappears with its next frame (within 60 s).
- The 10-minute switch-off applies on battery only; on USB with no LiPo it stays on.
- For the hub, it broadcasts its own battery as node 3 ([04 Protocol](04-protocol.md#portable-display-frames)) at power-up, every 5 min while on or dim, and with the session-ending flag as it switches off. Each takes about 0.2 s on air (decision 24).

### Screen

Always both loggers, side by side: name, temperature, logger battery (or "USB") and last update. The temperature shows only while current (heard in the last 3.5 min and not switched off), otherwise "--". The last-update line reads "now", "5 min ago", "2 h ago", "off", "not heard" or "sensor?". The display's own battery sits between the names.

![Portable display screen in four situations](img/display-screen.png)

The image is drawn from the firmware's own screen code by `firmware/tools/screen_preview/make_previews.py`; re-run it after changing `screen.cpp`.

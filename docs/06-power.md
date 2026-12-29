# 06 Power

[← Firmware](05-firmware.md) · [README](../README.md) · [Next: Enclosures →](07-enclosures.md)

A 12-hour session costs about 8 mAh, so a 1000 mAh LiPo covers roughly 90–110 sessions. The portable display is the hungry unit at about 6 days per charge.

> **All figures are estimates.** Measuring real sleep current and per-cycle charge on a finished logger is a build step ([08 Build guide](08-build-guide.md), step 9). Update this page with measured values.

## Logger: per wake cycle

| Phase | Hot tub | Sauna |
| --- | --- | --- |
| Boot from deep sleep, ~0.2 s at 40 mA | 8 mA·s | 8 mA·s |
| Sensor conversion | 11 mA·s (DS18B20 11-bit, 375 ms) | 3 mA·s (MAX31865 one-shot, ~75 ms) |
| Transmit, 165 ms at ~90 mA (SF9) | 15 mA·s | 15 mA·s |
| Battery read and housekeeping, ~0.1 s | 4 mA·s | 4 mA·s |
| **Total** | **≈ 38 mA·s (0.0106 mAh)** | **≈ 30 mA·s (0.0083 mAh)** |

## Logger: per session and life

| Scenario | Hot tub | Sauna |
| --- | --- | --- |
| One 12-hour session (720 transmissions) | 7.6 mAh | 6.0 mAh |
| Deep sleep at an assumed 50 µA, per day | 1.2 mAh | 1.2 mAh |
| One session every day | 8.8 mAh/day | 7.2 mAh/day |
| Life at one session a day (800 mAh usable) | ≈ 90 days | ≈ 110 days |
| Parked only | Self-discharge dominates | Self-discharge dominates |

"Usable" assumes 80% of rated capacity down to the 3.30 V cut-off.

## Portable display

| Mode | Draw | Life on 1000 mAh |
| --- | --- | --- |
| Radio receiving, ESP32 light sleep, OLED off | 5–7 mA | ≈ 6 days |
| OLED on (30 s per press) | +10–20 mA while lit | Negligible at a few presses an hour |
| Battery broadcast for the hub (0.2 s at 14 dBm every 5 min) | about 0.1 mA averaged | Negligible |

## Hub

USB powered. Wi-Fi plus continuous receive draws roughly 80–120 mA; any phone charger will do.

## Notes

- Heltec quotes about 15 µA in battery-powered deep sleep for the V3 family. Community measurements vary widely depending on whether the radio, OLED and Vext are properly shut down; 50 µA is a deliberately conservative assumption.
- Shortening the spreading factor from SF9 to SF7 cuts the transmit term by about two-thirds if range allows.

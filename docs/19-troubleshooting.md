# 19 Troubleshooting

[← Using it](18-using-it.md) · [README](../README.md)

Find your symptom, then try the fixes in order. Most answers come from the serial monitor, so start there.

## See what a board is saying

Connect the board by USB. From the `firmware` folder, run:

```bash
pio device monitor
```

It prints plain text. A healthy logger prints a line like this once a minute:

```
tx #12 PT100 107.79 ohm temp=20.00 batt=4012mV flags=0x00 h=12 (0)
```

| Part | Meaning |
| --- | --- |
| `#12` | Message number, one higher each time |
| `temp=` | Temperature in °C, or `nan` for no reading |
| `flags=` | `0x00` is healthy. Otherwise add up: 1 session ending, 2 sensor fault, 4 wrong sensor, 8 low battery, 10 (hex) on USB with no battery |
| `h=` | Hours left in the session |
| `(0)` | Radio result. `0` means sent; anything else is a RadioLib error code |

The hub and display print a matching `rx` line with the signal strength (RSSI) for each message they receive.

A logger is silent while it sleeps between readings, which is normal. Opening the monitor can restart a logger and end its session, so press its button again afterwards.

## Putting firmware on a board

| Symptom | Try |
| --- | --- |
| The computer shows no new serial port | Use a USB cable that carries data; many only charge. Then install the driver for the board's USB chip (CP2102, from Silicon Labs) |
| Upload can't connect | Hold **PRG**, tap **RST**, release **PRG**, then upload again. Press **RST** when it finishes |
| Upload goes to the wrong board | Unplug the others, or name the port with `--upload-port`. `pio device list` shows the ports |
| A logger won't accept an upload | It is asleep. Use the PRG and RST steps above |
| `Build with -D LOGGER_SAUNA or -D LOGGER_HOTTUB` | You are building a logger without its environment. Use `-e logger_sauna` or `-e logger_hottub` |

## Logger

| Symptom | Likely cause and fix |
| --- | --- |
| Screen stays dark | It is parked. Press the button on GPIO 7. PRG does nothing on a logger |
| Pressing the button does nothing | Check the button connects GPIO 7 (J3-18) to GND, and that it is a normally open type |
| "Check sensor cable" | Reseat the M8 connector, then check each core for continuity from plug to carrier |
| "Wrong sensor fitted" on the right sensor | Hot tub: DQ is being held high, so look for a short to Ve. Sauna: resistance is outside 80–160 Ω, so check the breakout's 3-wire jumpers |
| Battery reads 0 V, or shows USB power with a LiPo fitted | The `HELTEC_V32` setting is wrong for your board. Run `battery_sense_test` ([Firmware README](../firmware/README.md#set-it-up-for-your-boards)) |
| Battery voltage is slightly out | Set `BATT_CAL`: see [build guide step 7](08-build-guide.md#7-battery-calibration) |
| Screen is upside down | Add or remove `-D OLED_FLIP` for that environment in `platformio.ini` |
| Won't charge from a USB-C to USB-C cable | The panel socket has no CC resistors. Use a USB-A to USB-C cable |

### Hot tub probe (DS18B20)

| Symptom | Likely cause and fix |
| --- | --- |
| Always 85 °C | The probe lost power or was read too soon. Check the VDD wire goes to Ve |
| Drops out now and then | Long cable. Change the 4.7 kΩ pull-up to 3.3 kΩ, then 2.2 kΩ |
| Never found | Check the pull-up runs from DQ to **Ve**, not 3V3. Then run `hottub_wiring_test`, which names the faulty pin |
| Reads a few degrees out | Compare it with a thermometer you trust, at the temperature you care about. The project's own probe read about 3.5 °C low |

### Sauna probe (PT100)

| Symptom | Likely cause and fix |
| --- | --- |
| Fault `0x18` and 0 Ω | On the purple breakout, the small factory trace beside "24" has not been cut. See [02 Wiring](02-wiring.md#pt100-and-max31865-sauna) |
| Reads very wrong, but steadily | Check the reference resistor is 430 Ω, not 4300 Ω |
| Reads a degree or two high | Poor contact in one lead. Every 0.39 Ω adds about 1 °C. Check the connector |
| Any other fault | Run `rtd_test`, which shows the resistance and the fault once a second. A PT100 should be about 108 Ω at 20 °C |

## Hub

| Symptom | Likely cause and fix |
| --- | --- |
| Doesn't start after a power cut | PRG is being held down. Check the case's push-pin moves freely ([17](17-hub-case.md#push-pin)) |
| `LoRa-Hub-Setup` doesn't appear | It opens only with no Wi-Fi saved, or after 2 minutes of failing to join. Wait 2 minutes |
| Setup page doesn't open by itself | Browse to `http://192.168.4.1/settings` |
| Won't join your Wi-Fi | The board uses 2.4 GHz only. Check the password, and that your router offers a 2.4 GHz network |
| `lora-hub.local` doesn't load | Your phone must be on the same Wi-Fi. If it is, unplug the hub and plug it back in. Its screen shows its address for 8 seconds once it joins the Wi-Fi: use that instead |
| Page says the clock is not set | The hub needs internet access to get the time, and records nothing until it has it |
| "Updates are not allowed now" | The 10 minutes ran out, or the hub restarted. Press the pin twice quickly, or use the settings page |
| "That is not hub firmware" | Choose `firmware.bin` from `.pio/build/hub/`, not another unit's |
| Doesn't come back after an update | Give it 2 minutes, then unplug it and plug it back in. If it still doesn't start, upload by USB |
| Logger shows "Off" just after the hub starts | It is waiting for the time from the internet, for up to 2 minutes |
| Forgotten admin password | From the `firmware` folder, run `pio run -e hub -t erase`, then upload again. **This also deletes the history**, so download the CSV first |
| "Find my chat ID" finds nothing | Send your bot any message in Telegram first, then try again |
| No alerts, but the page works | Look at the Telegram status at the bottom of the page. 401 is a wrong token; 400 is a wrong chat ID |
| Only one "ready" alert | Intended. It re-arms after the temperature drops 2 °C below the ready point |

## Radio and range

| Symptom | Likely cause and fix |
| --- | --- |
| Nothing received, even side by side | Check every board is the 863–928 MHz version (HTIT-WB32LAF) with its antenna fitted. All units must have the same settings in `radio_config.h` |
| Misses readings at a distance | Move the hub nearer a window on that side, or higher up. The hub page shows the share of readings heard |
| `rx rejected` in the monitor | A damaged message, or someone else's. Harmless now and then |
| `radio error` at start | Press **RST**. If it stays, the board's radio may be faulty |

## Portable display

| Symptom | Likely cause and fix |
| --- | --- |
| Switches itself off | On battery it does this after 10 minutes with no logger running |
| Stays on `--` | Wait a minute for the next reading, and check the logger is on |
| Dark after pressing PRG to wake it | The board started in upload mode. Press **RST** |

## Still stuck?

Open an issue with the unit, your board's version, and the serial monitor's output. Remove your Wi-Fi name and address first: the hub prints both when it joins.

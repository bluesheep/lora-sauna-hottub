# 18 Using it

[← Hub case](17-hub-case.md) · [README](../README.md) · [Next: Troubleshooting →](19-troubleshooting.md)

Day-to-day use once everything is built. No technical knowledge needed.

## Take a reading

1. Plug the logger into its sensor cable and slide it onto its wall bracket.
2. Press the button. The screen shows the temperature for 30 seconds.
3. Leave it. It sends a reading every minute for 12 hours, then switches itself off.

To switch it off sooner, hold the button for 3 seconds. The screen says "Switch off?" while you hold. Do this before you unplug the logger, so the hub knows it was deliberate.

Each logger belongs to its own sensor. Swapping them does no damage, but the screen will say "Wrong sensor fitted".

## Logger buttons and screen

| You do | It does |
| --- | --- |
| Press while off | Starts a 12-hour session |
| Press while on | Shows the temperature for 30 seconds. The 12 hours are not extended |
| Hold for 3 seconds | Switches off |

| Screen says | Meaning |
| --- | --- |
| Ready | At or above 40 °C (hot tub) or 80 °C (sauna) |
| Not ready yet | Hot tub only: below 40 °C |
| Ready in about 15 min | Sauna only: an estimate from how fast it is warming |
| Almost ready | Sauna only: less than about 5 minutes to go |
| Warming up | Sauna only: more than about 2 hours to go |
| Warming up? | Sauna only: just switched on, too early to tell |
| Not heating | Sauna only: the temperature is hardly changing |
| Cooling down | Sauna only: the temperature is falling |
| On 2 h 15 min | How long this session has been running |
| Charge me! | Battery low: bring the logger in and charge it |
| Check sensor cable | No reading from the probe. Usually a loose connector |
| Wrong sensor fitted | This is the other logger's sensor |
| Battery flat | It has switched itself off to protect the battery |

## Portable display

It shows the sauna and hot tub side by side: temperature, that logger's battery, and when it was last heard.

| You do | It does |
| --- | --- |
| Press while off | Switches on. Readings appear as each logger next transmits, within about a minute |
| Press while on | Full brightness for 30 seconds, then it dims but keeps updating |
| Hold for 3 seconds | Switches off |

On battery, it switches itself off after 10 minutes with no logger running.

| Under the temperature | Meaning |
| --- | --- |
| now, 5 min ago | When the last reading arrived |
| off | The logger was switched off |
| not heard | Nothing received since the display came on |
| sensor? | The logger is running but its probe gives no reading |

`--` means there is no current temperature: nothing has arrived in the last 3.5 minutes, the logger is off, or its probe has a fault.

## Hub

Leave it plugged in. On the same Wi-Fi, open `http://lora-hub.local`.

- **Cards** show each unit's temperature, state, battery and signal, and while one is heating, about when it will be ready.
- **Charts** cover 12 hours, 24 hours, 7 days or 30 days. Dashed lines mark the ready temperatures.
- **Sessions** lists past uses: how long, how hot, and how long it took to get ready.
- **Download all readings** gives you a CSV file for a spreadsheet.

The hub's own screen shows the same readings as the portable display. It stays on while a logger is running and goes off 5 minutes after the last message. Press the pin on the front to wake it. Two quick presses are for [updates](#updating-the-hub). When you plug the hub in, it shows its web address for 8 seconds first.

| Card says | Meaning |
| --- | --- |
| Heating to 80° | Running, not there yet |
| Ready about 16:40 | The predicted time, from how fast it is warming. Treat it as a guide: it is roughest early on |
| Working it out | Too early to predict, or it has just been stirred or had its door opened. Wait about 10 minutes |
| Not warming enough to tell | The temperature is steady, falling, or levelling off too low |
| Ready | At or above the ready temperature |
| Under 80° | It was ready and has dropped back |
| Quiet 5 min | It was running, but nothing has arrived for that long |
| Off | Switched off, or not heard for 10 minutes |
| Sensor fault, Wrong sensor | As on the logger's screen |

### Alerts

Telegram messages look like `Sauna ready: 80.2 °C`. You can turn each kind on or off under **Settings**: ready, logger on, logger off and low battery.

To change the ready temperatures, use **Settings** as well (user name `admin`, and the password you chose). This changes the alerts and the web page. The word "Ready" on a logger's own screen is fixed at 40 °C and 80 °C when the firmware is built.

### Updating the hub

Once the hub has firmware from 2026-12-31 or later, new versions can go on over Wi-Fi.

1. Build it: from the `firmware` folder, run `pio run -e hub`.
2. Open `http://lora-hub.local/settings` and find **Firmware**.
3. Choose `firmware/.pio/build/hub/firmware.bin` and press **Install**.

It takes about a minute, then the hub restarts and any running session carries on. If the upload is cut off, the hub keeps its old version.

To let someone update it without the password, press the pin twice quickly. The screen says "Update on", and for 10 minutes anything on your Wi-Fi can install hub firmware. The command to use is in [05 Firmware](05-firmware.md#updating-over-wi-fi).

## Charging

| Unit | How |
| --- | --- |
| Loggers | Switch off, unplug the sensor, lift the case straight up off its bracket and bring it **indoors**. Charge through the USB-C socket underneath |
| Portable display | Fold back the cover on the right-hand side and plug in USB-C |
| Hub | Always plugged in. It has no battery |

- Only charge between 0 and 45 °C. The charger can't tell if the battery is too cold.
- Fit the dust caps: one on the sensor's plug, one in the logger's USB-C socket.
- Expect about 90 sessions per charge from the hot tub logger, 110 from the sauna logger, and about 6 days of continuous listening from the display. These are estimates, not measurements.

## Looking after it

- Swap or dry the silica gel pouches in the loggers if you see mist behind the window.
- Look at the hot tub probe's cable seal from time to time.
- Stop using any battery that is swollen or damaged. See [09 Safety](09-safety.md).

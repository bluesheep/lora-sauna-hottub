# 08 Build guide

[← Enclosures](07-enclosures.md) · [README](../README.md) · [Next: Safety →](09-safety.md)

Work through these steps in order. Each ends with a **Done when** check; do not move on until it passes. That way, when something goes wrong, you know it is in the step you just did.

New here? Read [Start here](00-start-here.md) first, and [Safety](09-safety.md) before you connect a battery. Stuck on a step? See [Troubleshooting](19-troubleshooting.md).

| Stage | Steps | What you have at the end |
| --- | --- | --- |
| Boards talking | 1 to 3 | Two boards passing messages by radio |
| Sensors | 4 and 5 | Correct temperatures on the bench |
| Loggers built | 6 to 9 | Finished electronics running on battery |
| Hub and display | 10 and 11 | A web page, phone alerts and a portable screen |
| Cases | 12 and 13 | Everything boxed, with plugs on the sensors |
| On site | 14 | In use |

**Building only part of it?** Skip step 4 without a hot tub logger, step 5 without a sauna logger, and step 11 without a display.

**You will need:** the parts in [01 Hardware](01-hardware.md), a multimeter, a soldering iron, a 3D printer, a computer with VS Code and PlatformIO, and ideally a µA-capable current meter (for example a Nordic PPK2) for step 9. You also need a USB-C cable that carries data. The loggers are built on perfboard carriers; the display has none. See [02 Wiring](02-wiring.md#wiring-method).

## Bench

### 1. Inspect the boards and batteries

1. Note the revision printed beside the antenna socket on each Heltec board and label each board. If the mark is hard to read, step 2 settles it: run [`battery_sense_test`](../firmware/tools/battery_sense_test/) once the toolchain is set up. The only revision difference the firmware cares about is the battery-sense enable level. If the mark reads **V4**, stop: that is a different board, and this design has not been checked against it.
2. On the back, check which variant box is marked: **HTIT-WB32LAF** is the 863–928 MHz board this project needs; HTIT-WB32LA is the 433/470 MHz version and will not work.
3. Measure each LiPo's plug polarity with a multimeter and compare it with the marking next to the Heltec battery socket.
4. Fit the antennas. Never transmit without an antenna attached.
5. Pick one of the two logger boards as the **bench board**. Solder headers to both logger boards with the pins pointing out the back, away from the OLED; they plug into their carriers in step 6. Leave the hub's and the portable display's boards bare: their cases clamp the board by its pin pads.

**Done when:** every board is labelled with its revision, every board is the LAF (863–928 MHz) variant, and every LiPo's polarity matches the board.

### 2. Set up your computer

PlatformIO turns the code into firmware and puts it on the boards ("flashing"). The commands and settings are explained in the [Firmware README](../firmware/README.md).

1. Install VS Code and the PlatformIO extension, or PlatformIO's command line.
2. Download this repository and open the `firmware/` folder.
3. For each board that will run on a battery, flash [`firmware/tools/battery_sense_test`](../firmware/tools/battery_sense_test/) with a LiPo connected and read the serial monitor; it reports whether that board needs `-D HELTEC_V32`. The project is set up for boards that do. For one that doesn't, delete the flag from its unit in `platformio.ini`.
4. Build each environment (`logger_hottub`, `logger_sauna`, `hub`, `display`), for example with `pio run -e hub`.

**Done when:** every board's battery-sense level is known, and all four environments build without errors.

### 3. Radio bench test

This checks the radio before any sensor is involved.

1. Check both boards have their antennas on.
2. Flash `logger_hottub` to the bench board and `hub` to one of the others. For example: `pio run -e logger_hottub -t upload`.
3. Start the logger. Its button is not fitted yet, so touch a jumper wire briefly between J3-18 (GPIO 7) and J3-1 (GND). Its screen shows "Check sensor cable", which is right: there is no probe yet.
4. Set up the hub's Wi-Fi now or leave it until step 10. Until you do, its screen shows the setup network's name instead of the readings, so watch it with `pio device monitor`.

**Done when:** the hub's serial monitor prints an `rx Hot tub` line about once a minute.

### 4. DS18B20

The hot tub's probe is digital: it sends its temperature as data over one wire. That wire needs a resistor pulling it up to 3.3 V.

1. On the bench board, wire the probe through an M8 socket with female jumper leads as in [02 Wiring](02-wiring.md), with the 4.7 kΩ pull-up from DQ to Vext.
2. Start a session and compare against a trusted thermometer in a mug of water.

**Done when:** readings are stable, within ±0.5 °C of the reference, with no 85 °C or CRC errors over 30 minutes. If errors appear, drop the pull-up to 3.3 kΩ, then 2.2 kΩ.

### 5. PT100 and MAX31865

The sauna's probe is a resistor that changes with temperature. The MAX31865 board measures it. The third wire lets it cancel out the resistance of the cable.

1. Confirm the breakout's reference resistor is 430 Ω. Read the tiny marking with care: `431` and `4300` both mean 430 Ω, which is right; `432` and `4301` mean 4300 Ω, which is for a PT1000.
2. Set the breakout's jumpers for 3-wire.
3. Meter the probe: red to red under 1 Ω; red to blue about 108 Ω at 20 °C. If your probe has other colours, the two wires that read under 1 Ω together are the pair.
4. Fit the M8 plug: reds on pins 1 and 4, blue on pin 3.
5. Wire the breakout to the bench board with female jumper leads, as in [02 Wiring](02-wiring.md#external-connections).
6. Flash `rtd_test`. It shows the resistance, temperature and fault once a second, on the screen and the serial monitor.
7. When that reads correctly, flash `logger_sauna`, start a session and check it agrees.

**Done when:** room temperature reads within ±1 °C of a reference and the fault register is 0. Unplug the probe: the fault flag must set.

### 6. Wire the loggers and display

The two loggers each get a perfboard carrier: the Heltec plugs into two female sockets on it, and everything external is wired to the carrier, never to the Heltec. See [Wiring method](02-wiring.md#wiring-method) and [11 Perfboard layouts](11-perfboard-layouts.md). The portable display has no carrier: solder its button's two wires, about 100 mm long, into the Heltec's J3-18 (GPIO 7) and J3-1 (GND) from underneath, and leave its headers off ([16](16-portable-display-case.md#wiring-and-assembly)).

1. Build each carrier as in [11 Perfboard layouts](11-perfboard-layouts.md#build-order): the two sockets, the button's JST-XH socket, and the 4.7 kΩ pull-up (hot tub) or the MAX31865 breakout set to 3-wire (sauna). Wire the M8 cable's cores to it (screw terminals on the MAX31865).
2. Run 26–28 AWG silicone-insulated wires on the solder side as in the [wire list](11-perfboard-layouts.md#wire-list): Vext, GND and the sensor GPIOs to the socket tails. Leave a little slack.
3. Wire the button to a JST-XH plug for its carrier socket (GPIO 7 to GND), and the panel USB-C socket to the carrier (red to 5V, black to GND).
4. Tack each wire bundle to the board with silicone or hot glue close to the pads, so strain does not sit on the solder joints.
5. Keep the iron well clear of the OLED's ribbon cable.

**Done when:** each logger reads its sensor as well as it did on the bench board in steps 4 and 5, with no jumper leads, and the button wakes all three units.

### 7. Battery calibration

1. Power each logger and the display from its LiPo.
2. Compare the reported battery voltage with a multimeter across the cell.
3. Divide the multimeter's voltage by the reported voltage. Add the answer to that unit's `build_flags` in `platformio.ini`, for example `-D BATT_CAL=1.02`, and flash it again.
4. Charge through the panel USB-C socket with a USB-C to USB-C cable; if nothing happens, the socket lacks CC resistors, so use a USB-A to C cable instead.

**Done when:** each board reports within ±20 mV of the multimeter, and the battery voltage rises when charging through the panel socket.

### 8. Session behaviour

1. Short press while parked: session starts, OLED shows the reading.
2. Short press during the session: status shows for 30 s; hours left does not reset.
3. Long press (3 s): the hub shows the node as "off".
4. To check that it switches itself off without waiting 12 hours, temporarily change `SESSION_MS` near the top of `firmware/logger/main.cpp` to `5 * 60 * 1000LL` (5 minutes) and flash it. Afterwards, change it back and flash again.
5. Plug the wrong sensor in each logger: "wrong sensor" must show.

**Done when:** all five behave as described in [05 Firmware](05-firmware.md).

### 9. Measure power

1. Put the current meter in series with the LiPo.
2. Measure parked deep-sleep current and the charge of one wake cycle.

**Done when:** parked current is under 100 µA, and [06 Power](06-power.md) is updated with the measured figures.

### 10. Hub Wi-Fi and Telegram

1. Power the hub. Join the `LoRa-Hub-Setup` Wi-Fi from a phone; the settings page opens (or browse to `192.168.4.1/settings`). Enter your home Wi-Fi and an admin password, and save.
2. Switch the phone back to your home Wi-Fi and open `http://lora-hub.local/settings` (or the address the hub's OLED shows for 8 s after it is plugged in). User name `admin`.
3. Follow the three Telegram steps on the page: create a bot with @BotFather, paste its token, message the bot, press "Find my chat ID", then "Send test message". Save.
4. Temporarily set the hot tub threshold to 10 °C (below room temperature) and start a hot tub session.

**Done when:** the test message, the "Hot tub logger on" alert and the "Hot tub ready" alert all arrive. Restore the thresholds (40 °C hot tub, 80 °C sauna).

### 11. Portable display

1. Flash `display` to the fourth board and power it from its LiPo.
2. Start a session on each logger.

**Done when:** a button press on the display shows both nodes with fresh readings.

## Mechanical

### 12. Print and assemble the enclosures

1. Print the logger bodies, lids and brackets in ASA or PETG, the lid gaskets and antenna washers in TPU 95A, and the indoor cases (see [07 Enclosures](07-enclosures.md) and the [enclosures README](../hardware/enclosures/README.md) for the STLs and print orientation).
2. Hot tub logger: press four M3 heat-set inserts into the lid pillars. Sauna logger: bolts cut their own thread in the printed pilots, so do not overtighten. Fit the button with its O-ring, the OLED window, the breather vent, the panel USB-C (two M2 bolts into the floor) and the SMA bulkhead (up through the roof from inside, TPU washer under the nut). Pass the M8 cable through its floor hole with a grommet or silicone and tie it to the cable-tie point.
3. Screw the carrier to its four posts (M2) and, on the sauna logger, the breakout to its two (M3); screw the right-hand carrier corners before plugging in the Heltec. Put the LiPo in its pocket on foam tape; add a silica gel pouch.
4. Lay the gasket in the groove lip-up, or fit 2 mm O-ring cord, and close the lid with four M3 countersunk bolts.

**Done when:** each logger's lid seats on the rim all round over the gasket, the button operates, and a session still works with the lid shut.

### 13. Terminate the sensors

1. Fit M8 plugs to both permanently mounted sensor cables.
2. Re-run the meter checks from steps 4 and 5 through the connector.

**Done when:** both sensors read correctly through their plugs on the bench.

## On site

### 14. Install

1. Fix the brackets: hot tub surround, and the sauna's outside wall away from the stove flue.
2. Hot tub: place the probe in the water (via the filter housing or a weighted float); route the lead to the bracket away from the tub's mains supply.
3. Sauna: pick a spot 150–300 mm below the ceiling on a wall away from the stove. From outside, drill straight through at the sheath diameter. Push the probe through until the whole sheath stands proud of the inside face; the thinner lead follows into the bore. Seal round the sheath with high-temperature silicone on the inside face, pack the outer end of the bore with insulation, and fit a timber guard over the tip.
4. Leave a drip loop before each M8 plug; fit dust caps.

**Done when:** both sensors are fixed, sealed and capped, with no cable near the hot tub's electrics or the stove flue.

That's the build finished. [Using it](18-using-it.md) covers day-to-day use, for you and anyone else in the house.

### 15. Commission

1. Slide each logger down onto its bracket, plug in, start a session.
2. Walk the portable display around the house; note any dead spots.
3. Compare each reading with a trusted thermometer; store offsets if needed.
4. Run a full 12-hour session on each logger.

**Done when:** no packet loss above 2% (from `seq` gaps), both "ready" alerts arrive on Telegram at 40 °C and 80 °C, and both loggers park themselves after 12 hours with a "session ended" message.

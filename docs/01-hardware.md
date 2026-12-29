# 01 Hardware

[← Start here](00-start-here.md) · [README](../README.md) · [Next: Wiring →](02-wiring.md)

Four identical Heltec boards form the system: two loggers, one hub and one portable display.

This is the list for all four units. Building fewer? Go by the **Used in** column. Before you order, check three things that are easy to get wrong: the Heltec's **frequency version**, the MAX31865's **reference resistor**, and the LiPo's **plug and polarity**. Each is explained in [Part notes](#part-notes).

## Bill of materials

| Item | Qty | Used in | Notes |
| --- | --- | --- | --- |
| Heltec WiFi LoRa 32 V3, 863–928 MHz variant | 4 | All units | ESP32-S3, SX1262, 0.96" OLED, LiPo charger, SH1.25 battery socket, U.FL antenna. Note the revision (V3 / V3.1 / V3.2) printed on the PCB |
| DS18B20 waterproof probe, 5 m lead | 1 | Hot tub logger | 3-wire (VDD, DQ, GND), stainless sheath |
| MAX31865 RTD breakout | 1 | Sauna logger | Must have a 430 Ω reference resistor for PT100 (4300 Ω is for PT1000) |
| PT100 probe, 3-wire | 1 | Sauna logger | Stainless sheath, braided high-temperature leads; two leads of one colour, one of another. Pushed through a sheath-diameter hole in the sauna wall, so only the sheath is in the hot room |
| 1000 mAh LiPo, 3.7 V | 3 | Loggers, portable display | SH1.25 2-pin plug. Check polarity before connecting. The one on the sauna bench build is labelled 102540, 1100 mAh, 4.07 Wh (about 10 × 25 × 40 mm); the power budget keeps the 1000 mAh figure |
| 16 mm metal IP67 momentary push button | 3 | Loggers, portable display | Normally open. LED ring optional. Black metal, solder lugs. Drawing: nut 19 mm across flats, 21.7 mm across corners; cap Ø11.6 mm; 23.5 mm overall including the screw lugs; 3.7 mm and 2 mm steps at the front (my reading of the drawing) |
| M8 3-pin cable with moulded connector, IP67 | 2 | Loggers | Cable is hardwired to the carrier and leaves the case through a hole with a gland or grommet; the connector on the free end mates with the sensor plug. No panel socket |
| M8 3-pin field-wireable plug, IP67 | 2 | Sensor cables | Terminates each permanently mounted sensor |
| M8 dust caps | 2 | Sensor plugs | Protect unmated plugs while loggers are away |
| 4.7 kΩ resistor | 1 | Hot tub logger | DS18B20 pull-up. Keep 2.2 kΩ and 3.3 kΩ spares for long-cable tuning |
| Adhesive breather vent membrane | 2 | Logger enclosures | Prevents condensation pumping |
| Silica gel pouch | 2 | Logger enclosures | |
| M3 and M2 bolts | — | Enclosures | M3 bolts into 2.5 mm printed pilots (sauna lid, breakout), or into four M3 heat-set inserts (hot tub lid, display and hub lids); M2 into 1.7 mm pilots (carrier corner holes) and two M2 for the panel USB-C. Case lists in the [enclosures README](../hardware/enclosures/README.md#hardware-for-one-case) |
| TPU 95A filament or 2 mm O-ring cord | — | Logger enclosures | Printed lid gasket (`logger-gasket.stl`), or the cord as the alternative; the antenna washer is also printed in TPU |
| Clear polycarbonate or acrylic sheet, ~1 mm | — | All enclosures | OLED window |
| ASA or PETG filament | — | All enclosures | Avoid PLA (softens at 55–60 °C) |
| 2.54 mm pin headers, 2 × 18-way | 2 sets | Loggers | Pins out the back, to plug into their carriers' sockets. The portable display and hub have none: each is clamped into its case lid |
| Female 1 × 18 socket strip, 2.54 mm | 4 | Carrier boards | Two per carrier; the Heltec plugs in. Gold-plated round-pin preferred ([11](11-perfboard-layouts.md)) |
| JST-XH 2-pin vertical socket, with latching housing or pigtail | 2 | Carrier boards | Button connector, so the button unplugs from the carrier |
| Silicone-insulated wire, 26–28 AWG | — | Loggers, portable display | Several colours |
| Perfboard | 2 | Carrier boards (loggers) | 30 × 70 mm for the sauna logger, 40 × 60 mm for the hot tub logger. The portable display has no carrier. Holds the Heltec's sockets, the pull-up or MAX31865 breakout and the button socket. Layouts in [11 Perfboard layouts](11-perfboard-layouts.md) |
| Female-to-female jumper leads | ~10 | Bench | Prototyping on the bench board |
| Panel-mount USB-C socket, 2-wire (5 V / GND), M2 screw flange | 2 | Loggers | Charge-only port so the case stays shut. Check whether CC resistors are built in. The portable display uses the Heltec's own USB-C through a slot in its case |
| Silicone USB-C dust plug | 2 | Loggers | Seals the charge port when not in use |
| U.FL to SMA bulkhead + 868 MHz whip antenna | 4 | All units | The logger cases take the whip on an SMA bulkhead through the roof, the display and hub cases through the top |
| Stick-on rubber feet, about 8 mm | 8 | Portable display, hub | Four under each base, so a press on the button doesn't slide it |

## Part notes

**Heltec board revision.** V3.2 changed the battery-voltage sense circuit: the ADC enable pin (GPIO 37) is active-low on V3/V3.1 and active-high on V3.2. Firmware selects this with a build flag; see [05 Firmware](05-firmware.md).

**Frequency variant.** The back of the board has tick-boxes for HTIT-WB32LA (433/470 MHz) and HTIT-WB32LAF (863–928 MHz). This project needs LAF.

**LiPo connector.** SH1.25 is the small 1.25 mm-pitch 2-pin connector. Many LiPos ship with JST-PH (2.0 mm) plugs, which do not fit, and SH1.25 leads are not polarity-standardised. Reversed polarity can destroy the on-board charger.

**MAX31865 breakout.** Most breakouts have solder jumpers for 2-, 3- or 4-wire RTDs. This project uses 3-wire; see [02 Wiring](02-wiring.md).

**Buttons.** If the button has an LED ring, check its rated voltage. Many are 12 V or 24 V and will be dim or dark at 3.3 V.

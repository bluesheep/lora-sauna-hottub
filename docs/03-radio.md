# 03 Radio

[← Wiring](02-wiring.md) · [README](../README.md) · [Next: Protocol →](04-protocol.md)

Raw LoRa point-to-point (not LoRaWAN) on the UK/EU 869.4–869.65 MHz short-range device sub-band, which allows a 10% duty cycle and up to 500 mW ERP.

## Settings

| Setting | Value | Why |
| --- | --- | --- |
| Frequency | 869.525 MHz | 10% duty cycle sub-band |
| Fallback | 868.3 MHz | 1% duty cycle, 25 mW ERP |
| Spreading factor | SF9 | Margin through stone walls; try SF7 once range is proven |
| Bandwidth | 125 kHz | Fits within the 250 kHz sub-band |
| Coding rate | 4/5 | |
| TX power | 14 dBm | Ample for garden distances |
| Preamble | 8 symbols | Default |
| Sync word | 0x12 (private) | Ignores LoRaWAN traffic (0x34) |
| CRC | On | |
| Library | [RadioLib](https://github.com/jgromes/RadioLib) | Supports the SX1262 and its TCXO on the Heltec V3 |

All units must use identical settings.

## Airtime and duty cycle

For a 16-byte payload with the settings above:

| Spreading factor | Airtime per packet | Per hour at 60 s interval | Duty cycle |
| --- | --- | --- | --- |
| SF7 | ~52 ms | ~3.1 s | 0.09% |
| SF9 | ~165 ms | ~9.9 s | 0.28% |

Both are far inside the 10% limit (360 s/hour) and would also pass the 1% fallback band (36 s/hour).

## No acknowledgements

Loggers transmit and go back to sleep. Receivers detect missed packets from gaps in the sequence number. Add acknowledgements and retries only if real-world loss is a problem; they would require the loggers to listen, which costs significant power.

## Other regions

Use your local band plan: for example 915 MHz in the US and Australia, with that region's power and dwell-time rules. Order the matching Heltec variant.

## References

- Ofcom IR2030, UK interface requirements for short-range devices
- ETSI EN 300 220, short-range devices 25 MHz to 1000 MHz

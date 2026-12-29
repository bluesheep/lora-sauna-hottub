# 09 Safety

[← Build guide](08-build-guide.md) · [README](../README.md) · [Next: Design decisions →](10-design-decisions.md)

The main hazards are LiPo temperature limits and keeping electronics away from sauna heat and hot tub mains.

## LiPo cells

- **Charge only between 0 and 45 °C.** The Heltec charger has no thermistor cut-off, so the design brings loggers indoors to charge.
- **Keep cells below 60 °C in use:** never put a logger inside the sauna or near a stove flue, and use a light-coloured case in direct sun.
- **Cold reduces capacity** below 0 °C; a 12-hour winter session still fits easily.
- **Check polarity** of every SH1.25 lead before first connection. Reversed polarity can destroy the on-board charger.
- Do not use swollen, punctured or crushed cells.

## Sauna (wood-fired)

- Only the PT100's metal sheath is exposed in the hot room. The lead, M8 connector, logger and LiPo all stay outside.
- Guard the exposed tip with a small timber cover, as on a sauna thermometer: it sits at sauna temperature and will burn on contact.
- Mount the logger and bracket well away from where the stove flue leaves the building.
- Keep the probe out of direct radiant line from the stove and stones; radiant heat reads high.
- Seal round the sheath with high-temperature silicone to preserve the vapour barrier.
- The M8 connector must be outside the hot room (most are rated to about 80–85 °C).

## Hot tub

- Loggers are battery-powered, low-voltage devices. Keep the probe lead and the logger physically separate from the hot tub's mains supply and control box; never route through it.
- The stainless probe sheath tolerates chlorine and bromine water. Inspect the cable seal periodically.

## Network

- The hub's settings page is LAN-only and password-protected; its status page is open to anyone on the LAN. Do not expose it to the internet.
- The Telegram bot token is stored in the hub's flash. Anyone with physical access could read it; revoke it via @BotFather if a board is lost.
- Never commit tokens or Wi-Fi credentials to the repository.

## Radio

- Stay within your region's power and duty-cycle limits ([03 Radio](03-radio.md)). The default configuration uses under 0.3% of air time.

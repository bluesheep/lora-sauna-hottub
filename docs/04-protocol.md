# 04 Protocol

[← Radio](03-radio.md) · [README](../README.md) · [Next: Firmware →](05-firmware.md)

One fixed 16-byte, little-endian, packed binary frame per reading. LoRa's own CRC catches corruption on air; the magic byte and application CRC reject other traffic that happens to share the sync word.

## Frame layout (version 1)

| Offset | Field | Type | Notes |
| --- | --- | --- | --- |
| 0 | `magic` | uint8 | `0xC7` |
| 1 | `version` | uint8 | `1` |
| 2 | `node_id` | uint8 | `1` hot tub, `2` sauna, `3` portable display |
| 3 | `flags` | uint8 | See below |
| 4 | `seq` | uint16 | +1 per packet; kept in RTC memory across deep sleep |
| 6 | `temp_cC` | int16 | °C × 100; `-32768` = no reading |
| 8 | `batt_mV` | uint16 | LiPo voltage in mV |
| 10 | `fault` | uint8 | MAX31865 fault register, or 1-Wire error code; `0` = OK |
| 11 | `session_h` | uint8 | Whole hours left in the session, 0–12 |
| 12 | `boot_count` | uint16 | +1 on cold boot only; reveals brown-out resets |
| 14 | `crc16` | uint16 | CRC-16/CCITT-FALSE over bytes 0–13 |

### Flags

| Bit | Meaning |
| --- | --- |
| 0 | Session ending: last packet before the logger parks |
| 1 | Sensor fault (see `fault`) |
| 2 | Wrong sensor detected on the M8 socket |
| 3 | Low battery (below 3.40 V) |
| 4 | Running on USB power |
| 5–7 | Reserved, send 0 |

### CRC

CRC-16/CCITT-FALSE: polynomial `0x1021`, initial value `0xFFFF`, no reflection, no final XOR. Check value for ASCII `"123456789"` is `0x29B1`.

## C definition

```c
#include <stddef.h>
#include <stdint.h>

#define FRAME_MAGIC   0xC7
#define FRAME_VERSION 1

enum { NODE_HOTTUB = 1, NODE_SAUNA = 2, NODE_DISPLAY = 3 };

enum {
  FLAG_SESSION_END = 1 << 0,
  FLAG_SENSOR_FAULT = 1 << 1,
  FLAG_WRONG_SENSOR = 1 << 2,
  FLAG_LOW_BATTERY = 1 << 3,
  FLAG_USB_POWER = 1 << 4,
};

typedef struct __attribute__((packed)) {
  uint8_t  magic;       // FRAME_MAGIC
  uint8_t  version;     // FRAME_VERSION
  uint8_t  node_id;     // NODE_HOTTUB, NODE_SAUNA or NODE_DISPLAY
  uint8_t  flags;       // FLAG_*
  uint16_t seq;
  int16_t  temp_cC;     // degC x 100, INT16_MIN = no reading
  uint16_t batt_mV;
  uint8_t  fault;
  uint8_t  session_h;   // hours left, 0-12
  uint16_t boot_count;
  uint16_t crc16;       // CRC-16/CCITT-FALSE over bytes 0..13
} lora_frame_t;

_Static_assert(sizeof(lora_frame_t) == 16, "frame must be 16 bytes");

static uint16_t crc16_ccitt(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  while (len--) {
    crc ^= (uint16_t)(*data++) << 8;
    for (int i = 0; i < 8; i++)
      crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
  }
  return crc;
}
```

## Python decoder

Useful for testing with a receiver on USB serial, or for any host-side tooling.

```python
import struct

FRAME_FMT = "<BBBBHhHBBHH"  # 16 bytes
FLAGS = ["session_end", "sensor_fault", "wrong_sensor", "low_battery", "usb_power"]


def crc16_ccitt(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) if crc & 0x8000 else (crc << 1)
            crc &= 0xFFFF
    return crc


def decode(frame: bytes) -> dict | None:
    if len(frame) != 16:
        return None
    (magic, version, node_id, flags, seq, temp_cc, batt_mv,
     fault, session_h, boot_count, crc) = struct.unpack(FRAME_FMT, frame)
    if magic != 0xC7 or version != 1 or crc16_ccitt(frame[:14]) != crc:
        return None
    return {
        "node": {1: "hot_tub", 2: "sauna", 3: "display"}.get(node_id, node_id),
        "seq": seq,
        "temp_c": None if temp_cc == -32768 else temp_cc / 100,
        "battery_v": batt_mv / 1000,
        "fault": fault,
        "session_hours_left": session_h,
        "boot_count": boot_count,
        "flags": [name for bit, name in enumerate(FLAGS) if flags >> bit & 1],
    }
```

## Portable display frames

The portable display sends the same frame as node `3` so the hub can track its battery (decision 24): at power-up, every 5 min while it is on, and once more as it switches off.

| Field | Display frame |
| --- | --- |
| `flags` | Session ending = switching off; low battery below 3.40 V; USB power when no LiPo is fitted |
| `temp_cC` | Always `-32768` |
| `fault`, `session_h` | Always `0` |
| `seq`, `boot_count` | As for the loggers |

Adding a node ID is not a layout change, so the version stays 1. Receivers that do not know node 3 ignore it.

## Versioning

Bump `version` for any layout change. Receivers drop frames with an unknown version rather than guessing.

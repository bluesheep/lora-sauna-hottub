// 16-byte LoRa frame, version 1. Layout and CRC from docs/04-protocol.md.
#pragma once
#include <stddef.h>
#include <stdint.h>

#define FRAME_MAGIC   0xC7
#define FRAME_VERSION 1

enum { NODE_HOTTUB = 1, NODE_SAUNA = 2, NODE_DISPLAY = 3 };  // display: battery only

enum {
  FLAG_SESSION_END = 1 << 0,
  FLAG_SENSOR_FAULT = 1 << 1,
  FLAG_WRONG_SENSOR = 1 << 2,
  FLAG_LOW_BATTERY = 1 << 3,
  FLAG_USB_POWER = 1 << 4,
};

typedef struct __attribute__((packed)) {
  uint8_t  magic;
  uint8_t  version;
  uint8_t  node_id;
  uint8_t  flags;
  uint16_t seq;
  int16_t  temp_cC;     // degC x 100, INT16_MIN = no reading
  uint16_t batt_mV;
  uint8_t  fault;
  uint8_t  session_h;
  uint16_t boot_count;
  uint16_t crc16;       // CRC-16/CCITT-FALSE over bytes 0..13
} lora_frame_t;

_Static_assert(sizeof(lora_frame_t) == 16, "frame must be 16 bytes");

static inline uint16_t crc16_ccitt(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  while (len--) {
    crc ^= (uint16_t)(*data++) << 8;
    for (int i = 0; i < 8; i++)
      crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
  }
  return crc;
}

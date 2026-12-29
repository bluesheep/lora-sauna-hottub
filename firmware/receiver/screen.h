// Portable display screen. No Arduino calls in here, so the host preview
// (tools/screen_preview) draws it pixel for pixel as the OLED does.
#pragma once
#include <U8g2lib.h>
#include <stdint.h>
#include "../common/lora_frame.h"

const uint32_t STALE_MS = 210 * 1000;  // three missed 60 s frames
const uint16_t LOW_BATT_MV = 3400;
const uint16_t NO_BATT_MV = 2500;  // below this the divider sees no LiPo: on USB

struct Node {
  const char* name;
  uint8_t id;
  bool heard;
  uint32_t at;     // millis() of the last frame
  lora_frame_t f;  // last frame
};

extern U8G2& display;

// Heard recently and not switched off: its temperature is current.
inline bool live(const Node& n, uint32_t now) {
  return n.heard && !(n.f.flags & FLAG_SESSION_END) && now - n.at < STALE_MS;
}

// Plain message: a bold heading and up to two lines under it.
void message(const char* heading, const char* line1, const char* line2);

// Both loggers, heard or not. battMv is the display's own battery.
void drawScreen(const Node& a, const Node& b, uint32_t now, uint16_t battMv);

#include "screen.h"
#include <limits.h>
#include <math.h>
#include <stdio.h>

// Layout under trial: 0 columns, 1 rows. The preview draws each.
int layout = 0;

static void centre(const char* str, int cx, int y) {
  display.drawStr(cx - display.getStrWidth(str) / 2, y, str);
}

void message(const char* heading, const char* line1, const char* line2) {
  display.clearBuffer();
  display.setFont(u8g2_font_helvB14_tr);
  centre(heading, 64, 20);
  display.setFont(u8g2_font_helvR10_tr);
  centre(line1, 64, 42);
  centre(line2, 64, 58);
  display.sendBuffer();
}

static void batteryIcon(int x, int y, uint16_t mv) {
  display.drawFrame(x, y, 16, 8);
  display.drawBox(x + 16, y + 2, 2, 4);
  int fill = ((int)mv - 3300) * 12 / 900;
  display.drawBox(x + 2, y + 2, fill < 0 ? 0 : fill > 12 ? 12 : fill, 4);
}

// Digits and a degree ring, baseline y; "--" when there is no current value.
// In digits, or narrow if that would be wider than maxW (100 degrees and up).
// Centred on cx, or with its right edge at right when cx < 0.
static void drawTemp(const Node& n, uint32_t now, const uint8_t* digits, const uint8_t* narrow,
                     int maxW, int y, int cx, int right) {
  char num[8];
  bool none = !live(n, now) || n.f.temp_cC == INT16_MIN;
  if (none) snprintf(num, sizeof num, "--");
  else snprintf(num, sizeof num, "%d", (int)lroundf(n.f.temp_cC / 100.0f));
  const uint8_t* fonts[] = {digits, narrow};
  int w, h, r, total;
  for (const uint8_t* font : fonts) {
    display.setFont(font);
    w = display.getStrWidth(num);
    h = display.getAscent();
    r = h >= 24 ? 3 : 2;
    total = none ? w : w + 2 * r + 2;
    if (total <= maxW) break;
  }
  int x = cx >= 0 ? cx - total / 2 : right - total;
  display.drawStr(x, y, num);
  if (!none) display.drawCircle(x + w + r + 1, y - h + r + 1, r);
}

// When it was last heard: "now", "5 min ago", "2 h ago"; or why there is no value.
static void lastUpdate(const Node& n, uint32_t now, char* buf, size_t len) {
  uint32_t mins = (now - n.at) / 60000;
  if (!n.heard) snprintf(buf, len, "not heard");
  else if (n.f.flags & FLAG_SESSION_END) snprintf(buf, len, "off");
  else if (n.f.temp_cC == INT16_MIN && mins < 4) snprintf(buf, len, "sensor?");
  else if (mins == 0) snprintf(buf, len, "now");
  else if (mins < 60) snprintf(buf, len, "%lu min ago", (unsigned long)mins);
  else snprintf(buf, len, "%lu h ago", (unsigned long)(mins / 60));
}

// A logger's battery: the icon, "USB" when it has no LiPo, nothing if never heard.
static void loggerBattery(const Node& n, int x, int y) {
  if (!n.heard) return;
  if (n.f.flags & FLAG_USB_POWER) {
    display.setFont(u8g2_font_helvR08_tr);
    display.drawStr(x, y + 8, "USB");
  } else {
    batteryIcon(x, y, n.f.batt_mV);
  }
}

// A column each: name, temperature, battery, last update. The display's own
// battery sits between the names.
static void drawColumns(const Node* list[2], uint32_t now, uint16_t battMv) {
  char buf[16];
  for (int y = 12; y < 64; y += 2) display.drawPixel(63, y);
  if (battMv >= NO_BATT_MV) batteryIcon(55, 1, battMv);
  for (int i = 0; i < 2; i++) {
    const Node& n = *list[i];
    int cx = 31 + 65 * i;
    display.setFont(u8g2_font_helvB08_tr);
    centre(n.name, cx, 9);
    drawTemp(n, now, u8g2_font_logisoso26_tr, u8g2_font_logisoso22_tr, 58, 40, cx, 0);
    loggerBattery(n, cx - 9, 44);
    lastUpdate(n, now, buf, sizeof buf);
    display.setFont(u8g2_font_helvR08_tr);
    centre(buf, cx, 63);
  }
}

// A row each: name over its battery and last update, temperature on the right.
// The display's own battery sits in the bottom-right corner.
static void drawRows(const Node* list[2], uint32_t now, uint16_t battMv) {
  char buf[16];
  for (int x = 0; x < 128; x += 2) display.drawPixel(x, 29);
  for (int i = 0; i < 2; i++) {
    const Node& n = *list[i];
    int top = 30 * i;
    display.setFont(u8g2_font_helvB10_tr);
    display.drawStr(0, top + 11, n.name);
    loggerBattery(n, 0, top + 16);
    lastUpdate(n, now, buf, sizeof buf);
    display.setFont(u8g2_font_helvR08_tr);
    display.drawStr(24, top + 24, buf);
    drawTemp(n, now, u8g2_font_logisoso22_tr, u8g2_font_logisoso22_tr, 128, top + 25, -1, 127);
  }
  if (battMv >= NO_BATT_MV) batteryIcon(110, 56, battMv);
  display.setFont(u8g2_font_helvR08_tr);
  if (battMv >= NO_BATT_MV) display.drawStr(110 - 4 - display.getStrWidth("display"), 63, "display");
}

void drawScreen(const Node& a, const Node& b, uint32_t now, uint16_t battMv) {
  const Node* list[2] = {&a, &b};
  display.clearBuffer();
  if (layout == 0) drawColumns(list, now, battMv);
  else drawRows(list, now, battMv);
  display.sendBuffer();
}

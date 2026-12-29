// Host preview of the portable display screen (receiver/screen.cpp). Draws it
// into U8g2's frame buffer for a few made-up situations and writes one PBM per
// situation and layout. Built and run by make_previews.py.
#include <limits.h>
#include <stdio.h>
#include "../../receiver/screen.h"

extern int layout;

class Canvas : public U8G2 {
 public:
  Canvas() { u8g2_Setup_ssd1306_128x64_noname_f(&u8g2, U8G2_R0, u8x8_byte_empty, u8x8_dummy_cb); }

  void save(const char* path) {
    FILE* f = fopen(path, "w");
    fprintf(f, "P1\n128 64\n");
    const uint8_t* buf = getBufferPtr();
    for (int y = 0; y < 64; y++) {
      for (int x = 0; x < 128; x++) fputc(buf[(y / 8) * 128 + x] >> (y % 8) & 1 ? '1' : '0', f);
      fputc('\n', f);
    }
    fclose(f);
  }
};

Canvas canvas;
U8G2& display = canvas;

const uint32_t NOW = 5 * 3600 * 1000;  // millis(), far enough in that ages are positive

Node heard(const char* name, uint8_t id, float tempC, uint16_t mv, uint32_t agoS, uint8_t flags = 0) {
  Node n = {name, id, true, NOW - agoS * 1000, {}};
  n.f.node_id = id;
  n.f.temp_cC = tempC < -270 ? INT16_MIN : (int16_t)(tempC * 100);
  n.f.batt_mV = mv;
  n.f.flags = flags;
  return n;
}

Node unheard(const char* name, uint8_t id) { return {name, id, false, 0, {}}; }

struct Situation {
  const char* file;
  Node sauna, hottub;
  uint16_t battMv;  // the display's own
};

int main(int argc, char** argv) {
  const char* dir = argc > 1 ? argv[1] : ".";
  Situation all[] = {
      {"both-on", heard("Sauna", NODE_SAUNA, 82.4, 3950, 20), heard("Hot tub", NODE_HOTTUB, 38.6, 3620, 100), 4010},
      {"one-heard", heard("Sauna", NODE_SAUNA, 104.7, 3810, 45), unheard("Hot tub", NODE_HOTTUB), 3900},
      {"off-and-lost", heard("Sauna", NODE_SAUNA, 64.0, 3700, 600, FLAG_SESSION_END),
       heard("Hot tub", NODE_HOTTUB, 39.9, 3450, 12 * 60, FLAG_LOW_BATTERY), 3380},
      {"fault-and-usb", heard("Sauna", NODE_SAUNA, -999, 3900, 30, FLAG_SENSOR_FAULT),
       heard("Hot tub", NODE_HOTTUB, 7.2, 1200, 10, FLAG_USB_POWER), 1500},
  };
  char path[256];
  for (layout = 0; layout < 2; layout++)
    for (const Situation& s : all) {
      drawScreen(s.sauna, s.hottub, NOW, s.battMv);
      snprintf(path, sizeof path, "%s/%s-%s.pbm", dir, layout ? "rows" : "columns", s.file);
      canvas.save(path);
    }
  return 0;
}

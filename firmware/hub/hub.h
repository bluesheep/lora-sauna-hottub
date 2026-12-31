// What the hub knows about each unit, shared by main.cpp and the web pages.
#pragma once
#include "../common/lora_frame.h"
#include "../receiver/screen.h"
#include "history.h"
#include "predict.h"

struct Tracked {
  Node n;            // last frame and when it came, as the OLED screen wants it
  float rssi, snr;   // of the last frame
  bool on;           // in a session; for the display, switched on
  bool readyArmed;   // the next reading at the ready temperature sends an alert
  bool batteryAlerted;
  bool resumeChecked;  // looked for a session cut short by the hub restarting
  SessionRec s;      // the session so far, while on
};

const int TRACKED = 3;
extern Tracked tracked[TRACKED];  // indexed by node ID - 1

// Ready temperature for a logger; 0 for the display.
float readyC(uint8_t node);
// When a logger should reach its ready temperature; on PREDICT_OK, seconds from now.
PredictState readyIn(uint8_t node, uint32_t& seconds);

// Sensor interface for the loggers. One implementation is compiled per node:
// sensor_max31865.cpp (sauna) or sensor_ds18b20.cpp (hot tub).
#pragma once
#include <stdint.h>

struct Reading {
  int16_t temp_cC;  // degC x 100, INT16_MIN = no reading
  uint8_t fault;    // sensor's own fault code, 0 = OK
  uint8_t flags;    // FLAG_SENSOR_FAULT or FLAG_WRONG_SENSOR, else 0
  char detail[24];  // short status for the OLED and serial
};

// Vext must already be on. Called once per wake.
Reading sensorRead();

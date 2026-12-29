// Sauna sensor: PT100 on a MAX31865 breakout, 3-wire, 430 ohm Rref.
// Pins from docs/02-wiring.md; wrong-sensor check from docs/05-firmware.md.
#ifdef LOGGER_SAUNA
#include <Arduino.h>
#include <Adafruit_MAX31865.h>
#include <limits.h>
#include "sensor.h"
#include "../common/lora_frame.h"

const int PIN_CS = 4;
const int PIN_SDI = 5;  // MOSI
const int PIN_SDO = 2;  // MISO
const int PIN_SCK = 6;

const float RREF = 430.0;
const float RNOMINAL = 100.0;
const float R_MIN = 80.0;   // a PT100 reads 80-160 ohm between about -50 and +155 C;
const float R_MAX = 160.0;  // outside that, something else is on the M8 socket

static Adafruit_MAX31865 rtd(PIN_CS, PIN_SDI, PIN_SDO, PIN_SCK);

Reading sensorRead() {
  Reading r = {INT16_MIN, 0, 0, ""};
  rtd.begin(MAX31865_3WIRE);
  rtd.enable50Hz(true);  // UK mains
  uint16_t raw = rtd.readRTD();  // one-shot, bias on only during the conversion
  uint8_t fault = rtd.readFault();
  float ohms = raw * RREF / 32768.0f;

  if (fault) {
    rtd.clearFault();
    r.fault = fault;
    r.flags = FLAG_SENSOR_FAULT;
    snprintf(r.detail, sizeof r.detail, "probe fault 0x%02X", fault);
  } else if (ohms < R_MIN || ohms > R_MAX) {
    r.flags = FLAG_WRONG_SENSOR;
    snprintf(r.detail, sizeof r.detail, "wrong sensor %.0f ohm", ohms);
  } else {
    r.temp_cC = (int16_t)lroundf(rtd.calculateTemperature(raw, RNOMINAL, RREF) * 100);
    snprintf(r.detail, sizeof r.detail, "PT100 %.2f ohm", ohms);
  }
  return r;
}
#endif

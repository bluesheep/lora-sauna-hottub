// Hot tub sensor: DS18B20 in 3-wire mode, 4.7 kohm pull-up to Vext.
// Pins from docs/02-wiring.md; wrong-sensor check from docs/05-firmware.md.
#ifdef LOGGER_HOTTUB
#include <Arduino.h>
#include <DallasTemperature.h>
#include <OneWire.h>
#include <driver/gpio.h>
#include <limits.h>
#include "sensor.h"
#include "../common/lora_frame.h"

const int PIN_DQ = 5;

const uint8_t FAMILY_DS18B20 = 0x28;  // first byte of its ROM ID
const uint8_t RESOLUTION_BITS = 11;   // 0.125 C steps, 375 ms conversion
const uint8_t READ_RETRIES = 2;
const uint8_t FAULT_NO_TEMP = 1;      // answered on the bus, but gave no valid temperature

// This probe reads low: about -2.7 C in melting ice and -3.9 C at 60 C (2026-11-03), so
// 3.5 C is right near the 40 C that matters. Any other probe is reported uncorrected.
const DeviceAddress CAL_ROM = {0x28, 0x31, 0xD8, 0xDE, 0x00, 0x00, 0x00, 0xB0};
const int16_t CAL_OFFSET_cC = 350;

static OneWire bus(PIN_DQ);
static DallasTemperature sensors(&bus);

// A PT100 cross-plugged here ties DQ to Vext through its low-ohm pair, so DQ cannot go low.
static bool dqTiedHigh() {
  gpio_set_direction((gpio_num_t)PIN_DQ, GPIO_MODE_INPUT_OUTPUT_OD);
  gpio_set_level((gpio_num_t)PIN_DQ, 0);
  delayMicroseconds(20);
  bool high = gpio_get_level((gpio_num_t)PIN_DQ) == 1;
  pinMode(PIN_DQ, INPUT);
  return high;
}

Reading sensorRead() {
  Reading r = {INT16_MIN, 0, 0, ""};
  DeviceAddress rom;
  sensors.begin();

  if (!sensors.getAddress(rom, 0)) {
    if (dqTiedHigh()) {
      r.flags = FLAG_WRONG_SENSOR;
      snprintf(r.detail, sizeof r.detail, "wrong sensor, DQ high");
    } else {
      r.flags = FLAG_SENSOR_FAULT;
      snprintf(r.detail, sizeof r.detail, "no probe found");
    }
    return r;
  }
  if (rom[0] != FAMILY_DS18B20) {
    r.flags = FLAG_WRONG_SENSOR;
    snprintf(r.detail, sizeof r.detail, "wrong sensor 0x%02X", rom[0]);
    return r;
  }

  sensors.setAutoSaveScratchPad(false);  // RAM only: this runs every wake, EEPROM would wear out
  sensors.setCheckForConversion(false);  // the probe reports "done" at once, so wait the full time
  sensors.setResolution(RESOLUTION_BITS);
  sensors.requestTemperatures();
  float temp = sensors.getTempC(rom, READ_RETRIES);

  if (temp == DEVICE_DISCONNECTED_C) {
    r.fault = FAULT_NO_TEMP;
    r.flags = FLAG_SENSOR_FAULT;
    snprintf(r.detail, sizeof r.detail, "probe gave no reading");
  } else {
    r.temp_cC = (int16_t)lroundf(temp * 100);
    if (memcmp(rom, CAL_ROM, sizeof rom) == 0) r.temp_cC += CAL_OFFSET_cC;
    char* out = r.detail + snprintf(r.detail, sizeof r.detail, "ROM ");
    for (uint8_t b : rom) out += sprintf(out, "%02X", b);
  }
  return r;
}
#endif

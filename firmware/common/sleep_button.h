// PRG button (GPIO 0): hold ~1.5 s to deep sleep; press again to wake.
// GPIO 0 is a strapping pin: if a wake ever lands in download mode, press RST.
#pragma once
#include <Arduino.h>
#include <esp_sleep.h>

const int PIN_PRG = 0;
const int PIN_VEXT_SLEEP = 36;  // HIGH = switched 3.3 V rail off (OLED)
const uint32_t SLEEP_HOLD_MS = 1500;

// Call every loop. Returns true once the button has been held long enough.
inline bool prgLongPressed() {
  static uint32_t downSince = 0;
  if (digitalRead(PIN_PRG) == HIGH) {
    downSince = 0;
    return false;
  }
  if (downSince == 0) downSince = millis();
  return millis() - downSince >= SLEEP_HOLD_MS;
}

// Blank the display first (display.setPowerSave(1)); this cuts Vext and sleeps.
[[noreturn]] inline void deepSleepUntilPrg() {
  while (digitalRead(PIN_PRG) == LOW) delay(10);  // wait for release, or we wake at once
  delay(50);
  pinMode(PIN_VEXT_SLEEP, OUTPUT);
  digitalWrite(PIN_VEXT_SLEEP, HIGH);
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);
  esp_deep_sleep_start();
}

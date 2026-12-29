// OLED bring-up for Heltec WiFi LoRa 32 V3.x: shows a greeting, battery
// voltage and uptime. Pins from docs/02-wiring.md.
#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>

const int PIN_VEXT = 36;     // LOW = switched 3.3 V rail on (powers the OLED)
const int PIN_ADC_CTRL = 37; // battery divider enable
const int PIN_VBAT = 1;
const int PIN_SDA = 17;
const int PIN_SCL = 18;
const int PIN_RST = 21;

#ifdef HELTEC_V32
const int ADC_CTRL_ON = HIGH;  // V3.2 and later
#else
const int ADC_CTRL_ON = LOW;   // V3 / V3.1
#endif

U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, PIN_RST, PIN_SCL, PIN_SDA);

float readVbat() {
  pinMode(PIN_ADC_CTRL, OUTPUT);
  digitalWrite(PIN_ADC_CTRL, ADC_CTRL_ON);
  delay(20);
  uint32_t mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_VBAT);
  pinMode(PIN_ADC_CTRL, INPUT);  // release the divider
  return (mv / 16.0f) * 4.9f / 1000.0f;
}

void setup() {
  pinMode(PIN_VEXT, OUTPUT);
  digitalWrite(PIN_VEXT, LOW);
  delay(50);
  display.begin();
}

void loop() {
  char line[32];
  display.clearBuffer();
  display.setFont(u8g2_font_helvB12_tr);
  display.drawStr(0, 14, "Hello, sauna!");
  display.setFont(u8g2_font_6x12_tr);
  display.drawStr(0, 30, "LoRa loggers project");
  snprintf(line, sizeof line, "Battery: %.2f V", readVbat());
  display.drawStr(0, 46, line);
  snprintf(line, sizeof line, "Uptime: %lu s", millis() / 1000);
  display.drawStr(0, 60, line);
  display.sendBuffer();
  delay(1000);
}

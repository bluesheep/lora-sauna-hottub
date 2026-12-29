// PT100 + MAX31865 bring-up on the sauna carrier: prints resistance,
// temperature and the fault register every second, and shows them on the OLED.
// Pins from docs/02-wiring.md; breakout set for 3-wire, 430 ohm Rref.
#include <Arduino.h>
#include <Adafruit_MAX31865.h>
#include <U8g2lib.h>
#include <Wire.h>

const int PIN_VEXT = 36;  // LOW = switched 3.3 V rail on (powers OLED and breakout)
const int PIN_CS = 4;
const int PIN_SDI = 5;    // MOSI
const int PIN_SDO = 2;    // MISO
const int PIN_SCK = 6;
const int PIN_SDA = 17;
const int PIN_SCL = 18;
const int PIN_RST = 21;

const float RREF = 430.0;
const float RNOMINAL = 100.0;

Adafruit_MAX31865 rtd(PIN_CS, PIN_SDI, PIN_SDO, PIN_SCK);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, PIN_RST, PIN_SCL, PIN_SDA);

void setup() {
  Serial.begin(115200);
  pinMode(PIN_VEXT, OUTPUT);
  digitalWrite(PIN_VEXT, LOW);
  delay(50);
  display.begin();
  rtd.begin(MAX31865_3WIRE);
}

void loop() {
  uint16_t raw = rtd.readRTD();
  float ohms = raw * RREF / 32768.0;
  float temp = rtd.temperature(RNOMINAL, RREF);
  uint8_t fault = rtd.readFault();
  Serial.printf("raw %5u  R %7.2f ohm  T %6.2f C  fault 0x%02X\n", raw, ohms, temp, fault);
  if (fault) rtd.clearFault();

  char line[32];
  display.clearBuffer();
  display.setFont(u8g2_font_helvB18_tr);
  snprintf(line, sizeof line, "%.1f C", temp);
  display.drawStr(0, 24, line);
  display.setFont(u8g2_font_6x12_tr);
  snprintf(line, sizeof line, "R %.2f ohm", ohms);
  display.drawStr(0, 44, line);
  snprintf(line, sizeof line, "fault 0x%02X", fault);
  display.drawStr(0, 60, line);
  display.sendBuffer();
  delay(1000);
}

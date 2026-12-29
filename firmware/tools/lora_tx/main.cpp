// LoRa bench transmitter for Heltec WiFi LoRa 32 V3.x: sends a protocol frame
// (docs/04-protocol.md) every 5 s, with the chip temperature standing in for a
// sensor. Radio settings from docs/03-radio.md. Fit the antenna before power-up.
#include <Arduino.h>
#include <RadioLib.h>
#include <U8g2lib.h>
#include <Preferences.h>
#include <Wire.h>
#include "../../common/lora_frame.h"
#include "../../common/sleep_button.h"

const int PIN_VEXT = 36;  // LOW = switched 3.3 V rail on (powers the OLED)
const int PIN_SDA = 17;
const int PIN_SCL = 18;
const int PIN_RST = 21;
const int PIN_ADC_CTRL = 37;  // battery divider enable
const int PIN_VBAT = 1;

#ifdef HELTEC_V32
const int ADC_CTRL_ON = HIGH;  // V3.2 and later
#else
const int ADC_CTRL_ON = LOW;   // V3 / V3.1
#endif

// SX1262 pins from docs/02-wiring.md: NSS, DIO1, RST, BUSY.
SX1262 radio = new Module(8, 14, 12, 13);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, PIN_RST, PIN_SCL, PIN_SDA);

uint16_t seq = 0;
uint16_t bootCount = 0;

uint16_t readVbatMv() {
  pinMode(PIN_ADC_CTRL, OUTPUT);
  digitalWrite(PIN_ADC_CTRL, ADC_CTRL_ON);
  delay(20);
  uint32_t mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_VBAT);
  pinMode(PIN_ADC_CTRL, INPUT);  // release the divider
  return (uint16_t)((mv / 16.0f) * 4.9f);
}

void show(const char* l1, const char* l2, const char* l3) {
  display.clearBuffer();
  display.setFont(u8g2_font_helvB12_tr);
  display.drawStr(0, 14, l1);
  display.setFont(u8g2_font_6x12_tr);
  display.drawStr(0, 32, l2);
  display.drawStr(0, 48, l3);
  display.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PRG, INPUT_PULLUP);
  Preferences prefs;
  prefs.begin("loratx", false);
  bootCount = prefs.getUShort("boots", 0) + 1;
  prefs.putUShort("boots", bootCount);
  prefs.end();
  pinMode(PIN_VEXT, OUTPUT);
  digitalWrite(PIN_VEXT, LOW);
  delay(50);
  display.begin();

  int16_t state = radio.begin(869.525, 125.0, 9, 5, 0x12, 14, 8, 1.8);
  radio.setDio2AsRfSwitch(true);
  radio.setCRC(true);
  if (state != RADIOLIB_ERR_NONE) {
    char msg[24];
    snprintf(msg, sizeof msg, "radio error %d", state);
    Serial.println(msg);
    show("TX FAILED", msg, "");
    while (true) delay(1000);
  }
  Serial.println("TX ready: 869.525 MHz SF9 BW125 14 dBm");
}

void loop() {
  lora_frame_t f = {};
  f.magic = FRAME_MAGIC;
  f.version = FRAME_VERSION;
  f.node_id = NODE_HOTTUB;
  f.seq = seq;
  f.temp_cC = (int16_t)(temperatureRead() * 100);
  f.batt_mV = readVbatMv();
  f.boot_count = bootCount;
  f.flags = FLAG_USB_POWER | (f.batt_mV < 3400 ? FLAG_LOW_BATTERY : 0);
  f.crc16 = crc16_ccitt((const uint8_t*)&f, sizeof f - 2);

  int16_t state = radio.transmit((uint8_t*)&f, sizeof f);

  char l2[32], l3[32];
  snprintf(l2, sizeof l2, "#%u %.1f C", f.seq, f.temp_cC / 100.0f);
  snprintf(l3, sizeof l3, "%.2f V %s", f.batt_mV / 1000.0f,
           state == RADIOLIB_ERR_NONE ? "sent" : "FAILED");
  Serial.printf("tx seq=%u temp=%.2f batt=%umV boots=%u (%d)\n", f.seq,
                f.temp_cC / 100.0f, f.batt_mV, f.boot_count, state);
  show("LoRa TX", l2, l3);
  seq++;
  for (int i = 0; i < 250; i++) {  // 5 s, polling the button every 20 ms
    if (prgLongPressed()) {
      show("Sleeping", "press PRG to wake", "");
      delay(800);
      display.setPowerSave(1);
      deepSleepUntilPrg();
    }
    delay(20);
  }
}

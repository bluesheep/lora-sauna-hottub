// Portable display (docs/05-firmware.md). Listens for logger frames
// (docs/04-protocol.md) and shows both loggers' latest readings (screen.cpp).
//
//   On   Bright screen, listening. Entered at power-up, on wake and on a short press.
//   Dim  The same screen at low brightness, still listening and updating, so it
//        can be read at a glance. Entered 30 s after the last press.
//   Off  Deep sleep, radio off, hears nothing. Entered on a 3 s hold, after 10 min
//        with no logger on (battery only), or when the battery is flat. Any press
//        switches it on; readings reappear as the loggers next transmit.
//
// Between events the ESP32 light-sleeps: the OLED keeps its picture and the radio
// keeps listening. Either button works: PRG on the board, or the one on GPIO 7.
//
// While on it broadcasts its own battery for the hub (node 3, no temperature):
// at power-up, every 5 min, and a session-ending frame as it switches off.
#include <Arduino.h>
#include <RadioLib.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <limits.h>
#include "../common/lora_frame.h"
#include "../common/radio_config.h"
#include "screen.h"

const int PIN_VEXT = 36;      // LOW = switched 3.3 V rail on (OLED)
const int PIN_ADC_CTRL = 37;  // battery divider enable
const int PIN_VBAT = 1;
const int PIN_SDA = 17;
const int PIN_SCL = 18;
const int PIN_OLED_RST = 21;
const gpio_num_t PIN_BUTTON = GPIO_NUM_7;  // carrier button, to GND
const gpio_num_t PIN_PRG = GPIO_NUM_0;     // on-board PRG button; strapping pin, press RST if a wake lands in download mode

#ifdef HELTEC_V32
const int ADC_CTRL_ON = HIGH;  // V3.2 and later
#else
const int ADC_CTRL_ON = LOW;   // V3 / V3.1
#endif
#ifndef BATT_CAL
#define BATT_CAL 1.0f  // measured / reported battery voltage, per board
#endif

const uint32_t BRIGHT_MS = 30 * 1000;
const uint32_t IDLE_OFF_MS = 10 * 60 * 1000;
const uint32_t REDRAW_MS = 15 * 1000;  // keeps "N min ago" current
const uint32_t LONG_PRESS_MS = 3000;
const uint8_t BRIGHT_CONTRAST = 0xCF;  // U8g2's default
const uint8_t DIM_CONTRAST = 0;
const uint16_t PARK_BATT_MV = 3300;
const uint32_t STATUS_MS = 5 * 60 * 1000;

RTC_DATA_ATTR uint16_t seq = 0;
RTC_DATA_ATTR uint16_t bootCount = 0;

Node sauna = {"Sauna", NODE_SAUNA};
Node hottub = {"Hot tub", NODE_HOTTUB};
Node* const nodes[] = {&sauna, &hottub};

SX1262 radio = new Module(RADIO_NSS, RADIO_DIO1, RADIO_RST, RADIO_BUSY);
// OLED_FLIP: the desk case holds the Heltec with its USB-C at the right (decision 29).
#ifdef OLED_FLIP
#define OLED_ROTATION U8G2_R2
#else
#define OLED_ROTATION U8G2_R0
#endif
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(OLED_ROTATION, PIN_OLED_RST, PIN_SCL, PIN_SDA);
U8G2& display = oled;
bool bright = false;
bool radioOk = false;
uint16_t battMv = 0;

bool buttonDown() { return digitalRead(PIN_BUTTON) == LOW || digitalRead(PIN_PRG) == LOW; }

bool onUsb() { return battMv < NO_BATT_MV; }

uint16_t readBattMv() {
  pinMode(PIN_ADC_CTRL, OUTPUT);
  digitalWrite(PIN_ADC_CTRL, ADC_CTRL_ON);
  delay(20);
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_VBAT);
  pinMode(PIN_ADC_CTRL, INPUT);  // release the divider
  return (uint16_t)((mv / 8.0f) * 4.9f * BATT_CAL);
}

// Dim drops the contrast and shortens the pre-charge, which dims it further.
void setBright(bool on) {
  bright = on;
  display.setContrast(on ? BRIGHT_CONTRAST : DIM_CONTRAST);
  display.sendF("ca", 0xD9, on ? 0xF1 : 0x11);
}

// Called when DIO1 is high: a frame (or a damaged one) is waiting.
void receive() {
  lora_frame_t f;
  int16_t state = radio.readData((uint8_t*)&f, sizeof f);
  size_t len = radio.getPacketLength();
  float rssi = radio.getRSSI(), snr = radio.getSNR();
  radio.startReceive();

  if (state != RADIOLIB_ERR_NONE || len != sizeof f || f.magic != FRAME_MAGIC ||
      f.version != FRAME_VERSION || crc16_ccitt((const uint8_t*)&f, sizeof f - 2) != f.crc16) {
    Serial.printf("rx rejected (%d, %u bytes)\n", state, (unsigned)len);
    return;
  }
  for (Node* n : nodes) {
    if (n->id != f.node_id) continue;
    n->f = f;
    n->at = millis();
    n->heard = true;
    Serial.printf("rx %s #%u temp=%.2f batt=%umV flags=0x%02X h=%u RSSI %.0f SNR %.1f\n", n->name,
                  f.seq, f.temp_cC == INT16_MIN ? NAN : f.temp_cC / 100.0f, f.batt_mV, f.flags,
                  f.session_h, rssi, snr);
    return;
  }
  Serial.printf("rx unknown node %u\n", f.node_id);
}

// Our own battery, for the hub. About 0.2 s on air; reception resumes after.
void sendStatus(bool ending) {
  lora_frame_t f = {};
  f.magic = FRAME_MAGIC;
  f.version = FRAME_VERSION;
  f.node_id = NODE_DISPLAY;
  if (ending) f.flags |= FLAG_SESSION_END;
  if (onUsb()) f.flags |= FLAG_USB_POWER;
  else if (battMv < LOW_BATT_MV) f.flags |= FLAG_LOW_BATTERY;
  f.seq = seq++;
  f.temp_cC = INT16_MIN;
  f.batt_mV = battMv;
  f.boot_count = bootCount;
  f.crc16 = crc16_ccitt((const uint8_t*)&f, sizeof f - 2);
  int16_t state = radio.transmit((uint8_t*)&f, sizeof f);
  radio.startReceive();
  Serial.printf("tx status #%u batt=%umV flags=0x%02X (%d)\n", f.seq, f.batt_mV, f.flags, state);
}

[[noreturn]] void switchOff(const char* why) {
  Serial.printf("off: %s\n", why);
  setBright(true);
  message(why, "Press the button", "to switch on");
  if (radioOk) sendStatus(true);
  delay(3000);
  radio.sleep();
  display.setPowerSave(1);
  while (buttonDown()) delay(10);  // wait for release, or we wake at once
  delay(50);
  digitalWrite(PIN_VEXT, HIGH);
  gpio_hold_en((gpio_num_t)PIN_VEXT);  // keep Vext off through deep sleep
  gpio_deep_sleep_hold_en();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  rtc_gpio_pullup_en(PIN_BUTTON);
  rtc_gpio_pulldown_dis(PIN_BUTTON);
  rtc_gpio_pullup_en(PIN_PRG);
  rtc_gpio_pulldown_dis(PIN_PRG);
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);  // keeps the pull-ups
  esp_sleep_enable_ext1_wakeup_io(BIT64(PIN_BUTTON) | BIT64(PIN_PRG), ESP_EXT1_WAKEUP_ANY_LOW);
  Serial.flush();
  esp_deep_sleep_start();
}

// Button held: true once it has been down for LONG_PRESS_MS.
bool heldLong() {
  uint32_t downSince = millis();
  bool warned = false;
  while (buttonDown()) {
    uint32_t held = millis() - downSince;
    if (held >= LONG_PRESS_MS) return true;
    if (held > 800 && !warned) {
      message("Switch off?", "Keep holding", "the button");
      warned = true;
    }
    delay(20);
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  gpio_hold_dis((gpio_num_t)PIN_VEXT);
  pinMode(PIN_VEXT, OUTPUT);
  digitalWrite(PIN_VEXT, LOW);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_PRG, INPUT_PULLUP);
  delay(50);
  display.begin();
  setBright(true);
  battMv = readBattMv();

  int16_t state = radio.begin(RADIO_FREQ_MHZ, RADIO_BW_KHZ, RADIO_SF, RADIO_CR, RADIO_SYNC,
                              RADIO_POWER_DBM, RADIO_PREAMBLE, RADIO_TCXO_V);
  if (state == RADIOLIB_ERR_NONE) {
    radio.setDio2AsRfSwitch(true);
    radio.setCRC(true);
    state = radio.startReceive();
  }
  if (state != RADIOLIB_ERR_NONE) {
    Serial.printf("radio error %d\n", state);
    switchOff("Radio error");
  }
  radioOk = true;
  if (esp_reset_reason() != ESP_RST_DEEPSLEEP) bootCount++;
  Serial.printf("display listening, battery %u mV\n", battMv);
  sendStatus(false);

  // Light-sleep wake sources. DIO1 is polled, not attached as an interrupt: the
  // level wake-up would turn an edge interrupt into an endless level one.
  gpio_wakeup_enable((gpio_num_t)RADIO_DIO1, GPIO_INTR_HIGH_LEVEL);
  gpio_wakeup_enable(PIN_BUTTON, GPIO_INTR_LOW_LEVEL);
  gpio_wakeup_enable(PIN_PRG, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();

  while (buttonDown()) delay(10);  // the press that woke us is not a press
  uint32_t brightUntil = millis() + BRIGHT_MS;
  uint32_t idleSince = millis();
  uint32_t nextDraw = millis();
  uint32_t nextStatus = millis() + STATUS_MS;

  for (;;) {
    bool changed = false;
    if (digitalRead(RADIO_DIO1) == HIGH) {
      receive();
      changed = true;
    }
    bool pressed = buttonDown();
    if (pressed) {
      setBright(true);  // so the "Switch off?" warning can be read
      if (heldLong()) switchOff("Switched off");
      Serial.println("on");
      changed = true;
    }
    uint32_t now = millis();
    if (changed) nextDraw = now;
    if (pressed) {
      brightUntil = now + BRIGHT_MS;
      idleSince = now;
    }
    if (bright && (int32_t)(now - brightUntil) >= 0) {
      setBright(false);
      Serial.println("dim");
    }
    for (Node* n : nodes)
      if (live(*n, now)) idleSince = now;
    if ((int32_t)(now - nextDraw) >= 0) {
      battMv = readBattMv();
      if (!onUsb() && battMv < PARK_BATT_MV) switchOff("Battery flat");
      if (!onUsb() && now - idleSince >= IDLE_OFF_MS) switchOff("No loggers on");
      if ((int32_t)(now - nextStatus) >= 0) {  // checked at each redraw: within 15 s
        sendStatus(false);
        nextStatus = now + STATUS_MS;
      }
      drawScreen(sauna, hottub, now, battMv);
      nextDraw = now + REDRAW_MS;
    }

    // Sleep until the next redraw or the dim, unless a frame or a press wakes us first.
    uint32_t wake = nextDraw;
    if (bright && (int32_t)(brightUntil - wake) < 0) wake = brightUntil;
    int32_t ms = (int32_t)(wake - millis());
    Serial.flush();
    esp_sleep_enable_timer_wakeup((uint64_t)max<int32_t>(ms, 1) * 1000);
    esp_light_sleep_start();
  }
}

void loop() {}

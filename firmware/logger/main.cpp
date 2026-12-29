// Logger firmware (docs/05-firmware.md). Parks in deep sleep until the button
// is pressed, then wakes every 60 s for 12 h to read the sensor and broadcast a
// 16-byte frame (docs/04-protocol.md). Short press: status on the OLED for 30 s.
// Long press (3 s): send a session-ending frame and park.
// Fit the antenna before power-up: the logger transmits as soon as a session starts.
#include <Arduino.h>
#include <Preferences.h>
#include <RadioLib.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <limits.h>
#include <sys/time.h>
#include "../common/lora_frame.h"
#include "../common/radio_config.h"
#include "sensor.h"

#if defined(LOGGER_SAUNA)
const uint8_t NODE_ID = NODE_SAUNA;
const char* const NODE_NAME = "Sauna";
#elif defined(LOGGER_HOTTUB)
const uint8_t NODE_ID = NODE_HOTTUB;
const char* const NODE_NAME = "Hot tub";
#else
#error "Build with -D LOGGER_SAUNA or -D LOGGER_HOTTUB"
#endif

const int PIN_VEXT = 36;      // LOW = switched 3.3 V rail on (OLED, sensor)
const int PIN_ADC_CTRL = 37;  // battery divider enable
const int PIN_VBAT = 1;
const int PIN_SDA = 17;
const int PIN_SCL = 18;
const int PIN_OLED_RST = 21;
const gpio_num_t PIN_BUTTON = GPIO_NUM_7;  // to GND; RTC pull-up, ext0 wake

#ifdef HELTEC_V32
const int ADC_CTRL_ON = HIGH;  // V3.2 and later
#else
const int ADC_CTRL_ON = LOW;   // V3 / V3.1
#endif
#ifndef BATT_CAL
#define BATT_CAL 1.0f  // measured / reported battery voltage, per board
#endif

const int64_t INTERVAL_MS = 60 * 1000;
const int64_t SESSION_MS = 12 * 3600 * 1000LL;
const int64_t SCREEN_MS = 30 * 1000;
const uint32_t LONG_PRESS_MS = 3000;
const uint16_t LOW_BATT_MV = 3400;
const uint16_t PARK_BATT_MV = 3300;
const uint16_t NO_BATT_MV = 2500;  // below this the divider sees no LiPo: on USB

// Session state survives deep sleep. Times are on the RTC clock (ms since cold boot).
RTC_DATA_ATTR bool inSession = false;
RTC_DATA_ATTR int64_t sessionEnd = 0;
RTC_DATA_ATTR int64_t nextTx = 0;
RTC_DATA_ATTR uint16_t seq = 0;
RTC_DATA_ATTR uint16_t bootCount = 0;
RTC_DATA_ATTR Reading last = {INT16_MIN, 0, 0, "no reading yet"};
RTC_DATA_ATTR uint16_t lastMv = 0;
RTC_DATA_ATTR bool lastSent = false;
// Last few minute-by-minute readings, newest last, for the warming-up estimate.
const int HIST = 6;
RTC_DATA_ATTR int16_t hist[HIST];
RTC_DATA_ATTR uint8_t histN = 0;

#ifndef READY_C
#define READY_C 80  // matches the terminal's default sauna threshold
#endif

// OLED_FLIP: the hot tub case turns the carrier 180 degrees (decision 26).
#ifdef OLED_FLIP
#define OLED_ROTATION U8G2_R2
#else
#define OLED_ROTATION U8G2_R0
#endif

SX1262 radio = new Module(RADIO_NSS, RADIO_DIO1, RADIO_RST, RADIO_BUSY);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(OLED_ROTATION, PIN_OLED_RST, PIN_SCL, PIN_SDA);
bool displayReady = false;

int64_t nowMs() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

bool buttonDown() { return digitalRead(PIN_BUTTON) == LOW; }

uint8_t hoursLeft() {
  int64_t left = sessionEnd - nowMs();
  if (!inSession || left <= 0) return 0;
  return (uint8_t)min<int64_t>(12, (left + 3599999) / 3600000);
}

void remember(const Reading& r) {
  if (r.temp_cC == INT16_MIN) {
    histN = 0;
    return;
  }
  if (histN == HIST) memmove(hist, hist + 1, sizeof hist[0] * (HIST - 1));
  else histN++;
  hist[histN - 1] = r.temp_cC;
}

// "Ready", "Ready in about 15 min", "Warming up" or "Cooling down". Hot tub: "Ready" or "Not ready yet".
void readiness(int deg, char* buf, size_t len) {
  if (deg >= READY_C) {
    snprintf(buf, len, "Ready");
    return;
  }
#ifdef LOGGER_HOTTUB
  // A tub warms a few degrees an hour, too slow for 6 readings to give a rate.
  snprintf(buf, len, "Not ready yet");
  return;
#endif
  float perMin = histN >= 3 ? (hist[histN - 1] - hist[0]) / 100.0f / (histN - 1) : 0;
  if (perMin >= 0.2f) {
    int mins = (int)((READY_C - deg) / perMin);
    if (mins < 5) snprintf(buf, len, "Almost ready");
    else if (mins <= 120) snprintf(buf, len, "Ready in about %d min", (mins + 2) / 5 * 5);
    else snprintf(buf, len, "Warming up");
  } else if (perMin <= -0.2f) {
    snprintf(buf, len, "Cooling down");
  } else {
    snprintf(buf, len, histN >= 3 ? "Not heating" : "Warming up?");
  }
}

// Minutes since the session started.
int onMins() { return (int)((nowMs() - (sessionEnd - SESSION_MS)) / 60000); }

uint16_t readBattMv() {
  pinMode(PIN_ADC_CTRL, OUTPUT);
  digitalWrite(PIN_ADC_CTRL, ADC_CTRL_ON);
  delay(20);
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_VBAT);
  pinMode(PIN_ADC_CTRL, INPUT);  // release the divider
  return (uint16_t)((mv / 8.0f) * 4.9f * BATT_CAL);
}

void displayOn() {
  if (!displayReady) {
    display.begin();
    displayReady = true;
  }
  display.clearBuffer();
}

void centre(const char* str, int y) {
  display.drawStr((128 - display.getStrWidth(str)) / 2, y, str);
}

// Plain message: a bold heading and up to two lines under it.
void message(const char* heading, const char* line1, const char* line2) {
  displayOn();
  display.setFont(u8g2_font_helvB14_tr);
  centre(heading, 20);
  display.setFont(u8g2_font_helvR10_tr);
  centre(line1, 42);
  centre(line2, 58);
  display.sendBuffer();
}

void batteryIcon(int x, int y, uint16_t mv) {
  display.drawFrame(x, y, 16, 8);
  display.drawBox(x + 16, y + 2, 2, 4);
  int fill = constrain((int)(mv - 3300) * 12 / 900, 0, 12);
  display.drawBox(x + 2, y + 2, fill, 4);
}

// The status screen is for someone outside the sauna deciding whether to go in:
// a big temperature and one plain line, nothing technical.
void showStatus(const Reading& r) {
  char buf[32];
  displayOn();
  display.setFont(u8g2_font_helvB08_tr);
  display.drawStr(0, 9, NODE_NAME);
  bool onUsb = lastMv < NO_BATT_MV;
  if (!onUsb && lastMv < LOW_BATT_MV)
    snprintf(buf, sizeof buf, "Charge me!");
  else if (inSession && onMins() < 60)
    snprintf(buf, sizeof buf, "On %d min", onMins());
  else if (inSession)
    snprintf(buf, sizeof buf, "On %d h %d min", onMins() / 60, onMins() % 60);
  else
    buf[0] = 0;
  display.drawStr(108 - 4 - display.getStrWidth(buf), 9, buf);
  if (!onUsb) batteryIcon(108, 1, lastMv);

  if (r.temp_cC == INT16_MIN) {
    display.setFont(u8g2_font_logisoso32_tr);
    centre("--", 46);
    display.setFont(u8g2_font_helvB10_tr);
    centre(r.flags & FLAG_WRONG_SENSOR ? "Wrong sensor fitted" : "Check sensor cable", 63);
  } else {
    int deg = (int)lroundf(r.temp_cC / 100.0f);
    snprintf(buf, sizeof buf, "%d", deg);
    display.setFont(u8g2_font_logisoso32_tr);
    int w = display.getStrWidth(buf);
    display.setFont(u8g2_font_helvB14_tr);
    int x = (128 - (w + 10 + display.getStrWidth("C"))) / 2;
    display.setFont(u8g2_font_logisoso32_tr);
    display.drawStr(x, 46, buf);
    display.drawCircle(x + w + 4, 18, 3);
    display.setFont(u8g2_font_helvB14_tr);
    display.drawStr(x + w + 10, 30, "C");
    display.setFont(u8g2_font_helvB10_tr);
    readiness(deg, buf, sizeof buf);
    centre(buf, 63);
  }
  display.sendBuffer();
}

int16_t transmit(lora_frame_t& f) {
  int16_t state = radio.begin(RADIO_FREQ_MHZ, RADIO_BW_KHZ, RADIO_SF, RADIO_CR, RADIO_SYNC,
                              RADIO_POWER_DBM, RADIO_PREAMBLE, RADIO_TCXO_V);
  if (state == RADIOLIB_ERR_NONE) {
    radio.setDio2AsRfSwitch(true);
    radio.setCRC(true);
    state = radio.transmit((uint8_t*)&f, sizeof f);
  }
  radio.sleep();
  return state;
}

// Read, transmit, and end the session if it is over or the battery is flat.
void cycle(bool forceEnd) {
  Reading r = sensorRead();
  uint16_t mv = readBattMv();
  bool onUsb = mv < NO_BATT_MV;
  bool end = forceEnd || nowMs() >= sessionEnd || (!onUsb && mv < PARK_BATT_MV);

  lora_frame_t f = {};
  f.magic = FRAME_MAGIC;
  f.version = FRAME_VERSION;
  f.node_id = NODE_ID;
  f.flags = r.flags | (onUsb ? FLAG_USB_POWER : 0) | (!onUsb && mv < LOW_BATT_MV ? FLAG_LOW_BATTERY : 0) |
            (end ? FLAG_SESSION_END : 0);
  f.seq = seq++;
  f.temp_cC = r.temp_cC;
  f.batt_mV = mv;
  f.fault = r.fault;
  f.session_h = end ? 0 : hoursLeft();
  f.boot_count = bootCount;
  f.crc16 = crc16_ccitt((const uint8_t*)&f, sizeof f - 2);
  int16_t state = transmit(f);

  last = r;
  remember(r);
  lastMv = mv;
  lastSent = state == RADIOLIB_ERR_NONE;
  if (end) inSession = false;
  Serial.printf("tx #%u %s temp=%.2f batt=%umV flags=0x%02X h=%u (%d)\n", f.seq, r.detail,
                r.temp_cC == INT16_MIN ? NAN : r.temp_cC / 100.0f, mv, f.flags, f.session_h, state);
}

[[noreturn]] void sleepNow() {
  while (buttonDown()) delay(10);  // wait for release, or ext0 wakes us at once
  delay(50);
  if (displayReady) display.setPowerSave(1);
  digitalWrite(PIN_VEXT, HIGH);
  gpio_hold_en((gpio_num_t)PIN_VEXT);  // keep Vext off through deep sleep
  gpio_deep_sleep_hold_en();
  rtc_gpio_pullup_en(PIN_BUTTON);
  rtc_gpio_pulldown_dis(PIN_BUTTON);
  esp_sleep_enable_ext0_wakeup(PIN_BUTTON, 0);
  if (inSession) esp_sleep_enable_timer_wakeup(max<int64_t>(1, nextTx - nowMs()) * 1000);
  Serial.flush();
  esp_deep_sleep_start();
}

// Shows why on the OLED for 3 s first, unless why is empty.
[[noreturn]] void park(const char* why) {
  if (*why) {
    message(why, "Press the button", "to switch on");
    delay(3000);
  }
  inSession = false;
  sleepNow();
}

void startSession() {
  inSession = true;
  sessionEnd = nowMs() + SESSION_MS;
  nextTx = nowMs();
  histN = 0;
  Serial.println("session started");
}

// Button held from wake: true once it has been down for LONG_PRESS_MS.
bool heldLong(uint32_t downSince) {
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
  delay(10);

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  int64_t screenUntil = 0;

  if (cause != ESP_SLEEP_WAKEUP_EXT0 && cause != ESP_SLEEP_WAKEUP_TIMER) {  // cold boot
    Preferences prefs;
    prefs.begin("logger", false);
    bootCount = prefs.getUShort("boots", 0) + 1;
    prefs.putUShort("boots", bootCount);
    prefs.end();
    inSession = false;
    radio.begin(RADIO_FREQ_MHZ, RADIO_BW_KHZ, RADIO_SF, RADIO_CR, RADIO_SYNC, RADIO_POWER_DBM,
                RADIO_PREAMBLE, RADIO_TCXO_V);
    radio.sleep();  // the SX1262 powers up in standby, which would drain the battery
    Serial.printf("%s logger, boot %u\n", NODE_NAME, bootCount);
    park("Sensor off");
  }

  if (!inSession) {
    if (cause != ESP_SLEEP_WAKEUP_EXT0) park("");
    startSession();
    screenUntil = nowMs() + SCREEN_MS;
  } else if (cause == ESP_SLEEP_WAKEUP_EXT0) {
    if (heldLong(millis())) {
      cycle(true);
      park("Switched off");
    }
    screenUntil = nowMs() + SCREEN_MS;
    Reading fresh = sensorRead();  // show it as it is now, not up to a minute ago
    showStatus(fresh);
  }

  // Awake: transmit when due; keep the OLED up until its timeout, watching the button.
  for (;;) {
    int64_t t = nowMs();
    if (t >= nextTx) {
      cycle(false);
      if (!inSession) {
        if (screenUntil) {
          showStatus(last);
          delay(3000);
        }
        park(lastMv >= NO_BATT_MV && lastMv < PARK_BATT_MV ? "Battery flat" : "Switched off");
      }
      nextTx += INTERVAL_MS;
      if (nextTx <= t) nextTx = t + INTERVAL_MS;
      if (screenUntil) showStatus(last);
    }
    if (t >= screenUntil && nextTx - t > 500) break;
    if (buttonDown()) {
      if (heldLong(millis())) {
        cycle(true);
        park("Switched off");
      }
      screenUntil = nowMs() + SCREEN_MS;  // short press: restart the 30 s
      showStatus(last);
    }
    delay(50);
  }
  sleepNow();
}

void loop() {}

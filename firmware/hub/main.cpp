// Hub (docs/05-firmware.md). Hears every unit's frames (docs/04-protocol.md),
// keeps their history, serves a status page and a settings page on the LAN,
// and sends Telegram alerts. USB powered and always listening.
//
//   Status page    http://lora-hub.local, or the address the OLED shows
//   Settings page  http://lora-hub.local/settings (user "admin")
//   First boot     join the LoRa-Hub-Setup Wi-Fi from a phone; the settings page opens
//
// The OLED shows both loggers as the portable display does. It switches off
// 5 min after the last logger message, PRG press or power-up; a logger message or
// a press wakes it. The hub's address shows for 8 s at power-up and whenever it
// changes, not on a press. A double press lets firmware be uploaded over Wi-Fi
// for 10 min; the OLED says so, and a single press goes back to the loggers. During Wi-Fi setup the OLED stays on with the
// instructions.
#include <Arduino.h>
#include <RadioLib.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <limits.h>
#include <time.h>
#include "../common/radio_config.h"
#include "history.h"
#include "hub.h"
#include "net.h"
#include "resume.h"
#include "settings.h"
#include "telegram.h"
#include "web.h"

const int PIN_VEXT = 36;  // LOW = switched 3.3 V rail on (OLED)
const int PIN_SDA = 17;
const int PIN_SCL = 18;
const int PIN_OLED_RST = 21;
const int PIN_PRG = 0;

const uint32_t LOST_MS = 10 * 60 * 1000;          // a logger this quiet has gone: close its session
const uint32_t DISPLAY_LOST_MS = 11 * 60 * 1000;  // the display reports every 5 min
const uint32_t CLOCK_WAIT_S = 2 * 60;  // after a start, wait this long for the clock before opening a session
const uint32_t OLED_ON_MS = 5 * 60 * 1000;
const uint32_t ADDRESS_MS = 8 * 1000;
const uint32_t REDRAW_MS = 1000;
const uint32_t DEBOUNCE_MS = 40;
const uint32_t DOUBLE_PRESS_MS = 700;  // between the starts of the two presses

Tracked tracked[TRACKED] = {{{"Hot tub", NODE_HOTTUB}}, {{"Sauna", NODE_SAUNA}},
                            {{"Display", NODE_DISPLAY}}};

static Predictor predictors[] = {Predictor(PREDICT_HOTTUB), Predictor(PREDICT_SAUNA)};  // by node ID - 1

SX1262 radio = new Module(RADIO_NSS, RADIO_DIO1, RADIO_RST, RADIO_BUSY);
// OLED_FLIP: the desk case holds the Heltec with its USB-C at the right (decision 30).
#ifdef OLED_FLIP
#define OLED_ROTATION U8G2_R2
#else
#define OLED_ROTATION U8G2_R0
#endif
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(OLED_ROTATION, PIN_OLED_RST, PIN_SCL, PIN_SDA);
U8G2& display = oled;
volatile bool frameWaiting = false;
uint32_t wokeAt = 0;  // millis() the OLED was last woken: a logger message, PRG press, boot or new address
uint32_t addressAt = 0;
bool addressOn = true;  // showing the hub's address, until ADDRESS_MS after addressAt
bool oledOn = true;
bool updateNotice = false;  // showing that updates are allowed

float readyC(uint8_t node) {
  if (node == NODE_HOTTUB) return cfg.hottubReadyC;
  if (node == NODE_SAUNA) return cfg.saunaReadyC;
  return 0;
}

// Seconds since boot; unlike millis() it does not wrap.
static uint32_t upSeconds() { return esp_timer_get_time() / 1000000; }

PredictState readyIn(uint8_t node, uint32_t& seconds) {
  if (node != NODE_HOTTUB && node != NODE_SAUNA) return PREDICT_WAIT;
  PredictState state = predictors[node - 1].predict(readyC(node), seconds);
  if (state == PREDICT_OK) {
    uint32_t ago = (millis() - tracked[node - 1].n.at) / 1000;
    seconds = seconds > ago ? seconds - ago : 0;
  }
  return state;
}

void IRAM_ATTR onFrame() { frameWaiting = true; }

String tempText(int16_t cC) {
  if (cC == INT16_MIN) return "no reading";
  char buf[16];
  snprintf(buf, sizeof buf, "%.1f °C", cC / 100.0f);
  return buf;
}

String unitName(const Tracked& t) {
  return t.n.id == NODE_DISPLAY ? String("Portable display") : String(t.n.name) + " logger";
}

void closeSession(Tracked& t, uint8_t reason) {
  t.on = false;
  // The display has no sessions; a session begun before the clock was set has no date.
  if (t.n.id == NODE_DISPLAY || !t.s.start) return;
  t.s.endReason = reason;
  historyAddSession(t.s);
}

void startSession(Tracked& t, const lora_frame_t& f, uint32_t now) {
  t.on = true;
  if (t.n.id != NODE_DISPLAY) predictors[t.n.id - 1].reset();
  t.readyArmed = true;
  t.batteryAlerted = false;
  t.s = {};
  t.s.start = now;
  t.s.node = f.node_id;
  t.s.startC = t.s.peakC = f.temp_cC;
  t.s.startMv = f.batt_mV;
  if (t.n.id != NODE_DISPLAY && cfg.alertStart)
    telegramAlert(unitName(t) + " on: " + tempText(f.temp_cC));
}

// Alerts once at the ready temperature; re-arms after a drop of cfg.rearmC.
void checkReady(Tracked& t, int16_t cC, uint32_t now) {
  float c = cC / 100.0f, ready = readyC(t.n.id);
  if (t.readyArmed && c >= ready) {
    t.readyArmed = false;
    if (!t.s.readyAt) t.s.readyAt = now;
    if (cfg.alertReady) telegramAlert(String(t.n.name) + " ready: " + tempText(cC));
  } else if (!t.readyArmed && c <= ready - cfg.rearmC) {
    t.readyArmed = true;
  }
}

// A logger's session that was running when the hub last stopped, from its
// recorded readings. from as rebuildSession.
bool findUnfinished(const Tracked& t, uint32_t now, uint32_t from, Resumed& r) {
  std::vector<Sample> samples;
  historyEach(now - 24 * 3600, [&](const Sample& x) {
    if (x.node == t.n.id && x.t < now) samples.push_back(x);
  });
  uint32_t after = 0;
  historyEachSession(50, [&](const SessionRec& x) {
    if (x.node == t.n.id && x.end > after) after = x.end;
  });
  return rebuildSession(samples, after, from, readyC(t.n.id), r);
}

// Files a session cut short by a restart whose logger has not carried it on.
void fileUnfinished(Tracked& t, uint32_t now) {
  Resumed r;
  if (!findUnfinished(t, now, 0, r)) return;
  r.s.endReason = END_LOST;
  historyAddSession(r.s);
  Serial.printf("%s: filed the session cut short by a restart\n", t.n.name);
}

// Carries on the session f belongs to, with no second "on" or "ready" alert.
bool resumeSession(Tracked& t, const lora_frame_t& f, uint32_t now) {
  Resumed r;
  if (!findUnfinished(t, now, earliestStart(now, f.session_h), r)) {
    fileUnfinished(t, now);
    return false;
  }
  t.on = true;
  t.s = r.s;
  t.s.missed += missedBetween(r.s.end, now);
  t.batteryAlerted = r.lowBattery;
  t.readyArmed = true;
  Predictor& p = predictors[t.n.id - 1];
  p.reset();
  for (const Sample& x : r.samples) {
    if (x.temp_cC == INT16_MIN) continue;
    float c = x.temp_cC / 100.0f;
    if (c >= readyC(t.n.id)) t.readyArmed = false;
    else if (c <= readyC(t.n.id) - cfg.rearmC) t.readyArmed = true;
    p.add(upSeconds() - (now - x.t), c);  // may wrap below 0; the predictor only takes differences
  }
  Serial.printf("%s: session carried on, %u readings\n", t.n.name, t.s.frames);
  return true;
}

void handleFrame(const lora_frame_t& f, float rssi, float snr) {
  if (f.node_id < NODE_HOTTUB || f.node_id > NODE_DISPLAY) {
    Serial.printf("rx unknown node %u\n", f.node_id);
    return;
  }
  Tracked& t = tracked[f.node_id - 1];
  uint32_t now = clockSet() ? time(nullptr) : 0;
  bool ending = f.flags & FLAG_SESSION_END;
  bool hasTemp = f.temp_cC != INT16_MIN;
  uint16_t gap = (uint16_t)(f.seq - t.n.f.seq - 1);  // frames missed since the last one

  bool logger = t.n.id != NODE_DISPLAY;
  bool resumed = false;
  if (logger && now && !t.resumeChecked) {
    t.resumeChecked = true;
    if (!t.on || !t.s.start) resumed = resumeSession(t, f, now);
  }
  // Just started and no clock yet: this may be a session to carry on, so wait to see.
  bool wait = logger && !now && upSeconds() < CLOCK_WAIT_S;
  if (!t.on && !ending && !wait) startSession(t, f, now);
  else if (t.on && !resumed && gap < 100) t.s.missed += gap;  // a bigger jump is a restarted logger

  t.n.f = f;
  t.n.at = millis();
  t.n.heard = true;
  t.rssi = rssi;
  t.snr = snr;
  // Not the display's own 5 min battery reports: the OLED doesn't show them.
  if (t.n.id != NODE_DISPLAY) wokeAt = t.n.at;

  if (t.on) {
    t.s.frames++;
    t.s.end = now;
    t.s.endMv = f.batt_mV;
    if (hasTemp && (t.s.peakC == INT16_MIN || f.temp_cC > t.s.peakC)) t.s.peakC = f.temp_cC;
    if (hasTemp && t.n.id != NODE_DISPLAY) {
      predictors[t.n.id - 1].add(upSeconds(), f.temp_cC / 100.0f);
      checkReady(t, f.temp_cC, now);
    }
  }
  if ((f.flags & FLAG_LOW_BATTERY) && !t.batteryAlerted) {
    t.batteryAlerted = true;
    char buf[64];
    snprintf(buf, sizeof buf, " battery low: %.2f V", f.batt_mV / 1000.0f);
    if (cfg.alertBattery) telegramAlert(unitName(t) + buf);
  }
  if (ending && t.on) {
    if (t.n.id != NODE_DISPLAY && cfg.alertEnd)
      telegramAlert(unitName(t) + " off: " + tempText(f.temp_cC));
    closeSession(t, END_OFF);
  }
  if (now) {
    Sample s = {now, f.node_id, f.flags, f.temp_cC, f.batt_mV,
                (int8_t)constrain(lroundf(rssi), -128, 127), (int8_t)constrain(lroundf(snr), -128, 127)};
    historyAdd(s);
  }
  Serial.printf("rx %s #%u temp=%.2f batt=%umV flags=0x%02X h=%u RSSI %.0f SNR %.1f\n", t.n.name,
                f.seq, hasTemp ? f.temp_cC / 100.0f : NAN, f.batt_mV, f.flags, f.session_h, rssi, snr);
}

void receive() {
  frameWaiting = false;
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
  handleFrame(f, rssi, snr);
}

// A unit heard from nothing for a while has gone: a flat battery, out of range,
// or unplugged without a long press. No alert; the status page shows it.
void checkLost() {
  static uint32_t clockAt = 0;  // upSeconds() when the clock was first seen set
  if (!clockAt && clockSet()) clockAt = max<uint32_t>(upSeconds(), 1);
  for (Tracked& t : tracked) {
    if (t.n.id != NODE_DISPLAY && !t.resumeChecked && clockAt &&
        upSeconds() > clockAt + LOST_MS / 1000) {
      t.resumeChecked = true;
      if (!t.on) fileUnfinished(t, time(nullptr));
    }
    uint32_t limit = t.n.id == NODE_DISPLAY ? DISPLAY_LOST_MS : LOST_MS;
    if (t.on && millis() - t.n.at > limit) {
      Serial.printf("%s went quiet\n", t.n.name);
      closeSession(t, END_LOST);
    }
  }
}

// Shows the address when the hub first joins the Wi-Fi and if the router later
// gives it another. A reconnect at the same address leaves the OLED alone.
void announceAddress(uint32_t now) {
  static uint32_t lastCheck = 0;
  static String announced;
  if (now - lastCheck < REDRAW_MS) return;
  lastCheck = now;
  String addr = netAddress();
  if (addr.isEmpty() || addr == announced) return;
  announced = addr;
  addressOn = true;
  wokeAt = addressAt = now;
}

void updateOled() {
  static uint32_t nextDraw = 0;
  static uint32_t lastPress = 0, upAt = 0;
  static bool isUp = true, pressedOnce = false, updateWas = false;
  uint32_t now = millis();
  bool down = digitalRead(PIN_PRG) == LOW;
  if (down && isUp && now - upAt >= DEBOUNCE_MS) {  // seen up long enough not to be contact bounce
    wokeAt = now;
    nextDraw = now;
    addressOn = false;
    updateNotice = false;
    bool second = pressedOnce && now - lastPress < DOUBLE_PRESS_MS;
    if (second) webAllowUpdate();
    pressedOnce = !second;
    lastPress = now;
    if (second) updateNotice = true;
  }
  if (!down && !isUp) upAt = now;
  isUp = !down;

  // The settings page can open the window too.
  uint32_t updateLeft = webUpdateSecondsLeft();
  if (updateLeft && !updateWas) updateNotice = true;
  updateWas = updateLeft > 0;
  if (!updateLeft) updateNotice = false;
  if (updateNotice) wokeAt = now;

  bool setup = netSetupMode();
  if (!setup) announceAddress(now);
  if (now - addressAt >= ADDRESS_MS) addressOn = false;
  if (!setup && now - wokeAt >= OLED_ON_MS) {
    if (oledOn) display.setPowerSave(1);
    oledOn = false;
    return;
  }
  if (!oledOn) {
    display.setPowerSave(0);
    nextDraw = now;
  }
  oledOn = true;
  if ((int32_t)(now - nextDraw) < 0) return;
  nextDraw = now + REDRAW_MS;

  String addr = netAddress();
  if (setup) message("Set up Wi-Fi", "Join the network", SETUP_SSID);
  else if (updateNotice) {
    char left[24];
    snprintf(left, sizeof left, "%lu min left", (unsigned long)(updateLeft + 59) / 60);
    message("Update on", addr.isEmpty() ? "No Wi-Fi" : addr.c_str(), left);
  } else if (addressOn)
    message("LoRa hub", addr.isEmpty() ? "Joining Wi-Fi" : "lora-hub.local", addr.c_str());
  else drawScreen(tracked[NODE_SAUNA - 1].n, tracked[NODE_HOTTUB - 1].n, now, 0);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PRG, INPUT_PULLUP);
  pinMode(PIN_VEXT, OUTPUT);
  digitalWrite(PIN_VEXT, LOW);
  delay(50);
  display.begin();
  message("LoRa hub", "Starting", "");

  loadSettings();
  historyBegin();
  telegramBegin();

  int16_t state = radio.begin(RADIO_FREQ_MHZ, RADIO_BW_KHZ, RADIO_SF, RADIO_CR, RADIO_SYNC,
                              RADIO_POWER_DBM, RADIO_PREAMBLE, RADIO_TCXO_V);
  if (state == RADIOLIB_ERR_NONE) {
    radio.setDio2AsRfSwitch(true);
    radio.setCRC(true);
    radio.setPacketReceivedAction(onFrame);
    state = radio.startReceive();
  }
  if (state != RADIOLIB_ERR_NONE) {
    Serial.printf("radio error %d\n", state);
    message("Radio error", String(state).c_str(), "Press RST to retry");
    for (;;) delay(1000);
  }

  netBegin();
  webBegin();
  wokeAt = addressAt = millis();
  Serial.println("hub listening");
}

void loop() {
  if (frameWaiting) receive();
  checkLost();
  netLoop();
  webLoop();
  updateOled();
  delay(2);
}

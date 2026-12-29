// Hot tub carrier wiring check, no probe or antenna needed (it never transmits).
// Checks the DS18B20 pull-up and every free header pin for wrong rails, shorts to
// GND and joins between pins, naming the pin when a wire is in the wrong place.
// Then stays live: reports which GPIO the button pulls low, and with no probe fitted
// holds DQ low for 2 s in every 4 s so a meter can tell M8 pin 4 from pin 1.
// Fit a probe and it reports the ROM ID and temperature instead, through the logger's
// own driver. The checks turn Vext off first, so the first read is a power-up read.
// Results on serial and the OLED; RST runs the checks again. Pins: docs/02-wiring.md.
#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <driver/gpio.h>
#include <limits.h>
#include "../../logger/sensor.h"

const int PIN_VEXT = 36;  // LOW = switched 3.3 V rail on (OLED, sensor)
const int PIN_DQ = 5;
const int PIN_BUTTON = 7;
const int PIN_CONTROL = 4;  // unwired neighbour, proves the ADC keeps the pull-down on
const int PIN_SDA = 17;
const int PIN_SCL = 18;
const int PIN_RST = 21;

const uint32_t VEXT_OFF_MS = 3000;  // the rail's capacitors drain slowly, through R1
const int PULLDOWN_KOHM = 45;       // ESP32-S3 internal, nominal and loose
const int RAIL_MV = 3300;
const int WEAK_PULLUP_MV = 2400;    // with the pull-down: R1 above about 17 kohm

// Header pins with no job on the board, so a wire on the wrong one gets found.
struct HeaderPin {
  int gpio;
  const char* pad;
};
const HeaderPin PINS[] = {
    {2, "J3-13"},  {3, "J3-14"},  {4, "J3-15"},  {5, "J3-16"},  {6, "J3-17"},
    {7, "J3-18"},  {38, "J3-11"}, {39, "J3-10"}, {40, "J3-9"},  {41, "J3-8"},
    {42, "J3-7"},  {45, "J3-6"},  {46, "J3-5"},  {19, "J2-18"}, {20, "J2-17"},
    {26, "J2-15"}, {48, "J2-14"}, {47, "J2-13"}, {33, "J2-12"}, {34, "J2-11"},
};
const int NPINS = sizeof PINS / sizeof PINS[0];

enum Kind { FLOATING, ON_VEXT, ON_LIVE_RAIL, ON_GND };
const char* const KIND_TEXT[] = {"nothing wired", "pulled to Vext", "pulled to an always-on rail",
                                 "shorted to GND"};

U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, PIN_RST, PIN_SCL, PIN_SDA);

Kind kinds[NPINS];
bool wasLow[NPINS];
bool pullupOk = false;
bool pinsOk = true;
char buttonText[22] = "Button: press it";
char probeText[22] = "Probe: none yet";

void setAll(int mode) {
  for (int i = 0; i < NPINS; i++) pinMode(PINS[i].gpio, mode);
  delay(5);
}

// Read every pin with each internal pull, with Vext on and off.
void classify() {
  bool upOn[NPINS], downOn[NPINS], downOff[NPINS];
  digitalWrite(PIN_VEXT, LOW);
  delay(100);
  setAll(INPUT_PULLUP);
  for (int i = 0; i < NPINS; i++) upOn[i] = digitalRead(PINS[i].gpio);
  setAll(INPUT_PULLDOWN);
  for (int i = 0; i < NPINS; i++) downOn[i] = digitalRead(PINS[i].gpio);
  digitalWrite(PIN_VEXT, HIGH);
  delay(VEXT_OFF_MS);
  for (int i = 0; i < NPINS; i++) downOff[i] = digitalRead(PINS[i].gpio);
  digitalWrite(PIN_VEXT, LOW);
  delay(100);
  for (int i = 0; i < NPINS; i++) {
    kinds[i] = !upOn[i] ? ON_GND : !downOn[i] ? FLOATING : downOff[i] ? ON_LIVE_RAIL : ON_VEXT;
    Serial.printf("GPIO %2d %-5s  up=%d down=%d vext_off=%d  %s\n", PINS[i].gpio, PINS[i].pad, upOn[i],
                  downOn[i], downOff[i], KIND_TEXT[kinds[i]]);
  }
}

Kind kindOf(int gpio) {
  for (int i = 0; i < NPINS; i++)
    if (PINS[i].gpio == gpio) return kinds[i];
  return FLOATING;
}

// A pull-up through R1 lets the pin pull the line low; a wire straight to a rail does not.
bool canPullLow(int gpio) {
  gpio_set_direction((gpio_num_t)gpio, GPIO_MODE_INPUT_OUTPUT_OD);
  gpio_set_level((gpio_num_t)gpio, 0);
  delayMicroseconds(20);
  bool low = gpio_get_level((gpio_num_t)gpio) == 0;
  pinMode(gpio, INPUT);
  return low;
}

// Rough: the ADC tops out near 3.1 V, so this tells 4.7k from 47k, not 4.7k from 2.2k.
int mvAgainstPulldown(int gpio) {
  analogReadMilliVolts(gpio);  // attaches the pin to the ADC, which clears its pulls
  gpio_pullup_dis((gpio_num_t)gpio);
  gpio_pulldown_en((gpio_num_t)gpio);
  delay(5);
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(gpio);
  return mv / 8;
}

void checkPullup() {
  Kind dq = kindOf(PIN_DQ);
  if (dq != ON_VEXT) {
    Serial.printf("FAIL  pull-up: GPIO %d is %s, expected pulled to Vext\n", PIN_DQ, KIND_TEXT[dq]);
    return;
  }
  if (!canPullLow(PIN_DQ)) {
    Serial.printf("FAIL  pull-up: GPIO %d is wired straight to Vext, no resistor in the path\n", PIN_DQ);
    return;
  }
  int mv = mvAgainstPulldown(PIN_DQ);
  int control = mvAgainstPulldown(PIN_CONTROL);
  Serial.printf("      GPIO %d %d mV against the pull-down, roughly %d kohm (unwired GPIO %d: %d mV)\n",
                PIN_DQ, mv, mv ? PULLDOWN_KOHM * (RAIL_MV - mv) / mv : 0, PIN_CONTROL, control);
  if (mv < WEAK_PULLUP_MV) {
    Serial.printf("FAIL  pull-up: too weak on GPIO %d, check R1 is 4.7 kohm\n", PIN_DQ);
    return;
  }
  Serial.printf("PASS  pull-up: GPIO %d goes to Vext through a resistor\n", PIN_DQ);
  pullupOk = true;
}

void checkOtherPins() {
  for (int i = 0; i < NPINS; i++) {
    if (PINS[i].gpio == PIN_DQ || kinds[i] == FLOATING) continue;
    Serial.printf("FAIL  GPIO %d (%s) is %s, expected nothing wired\n", PINS[i].gpio, PINS[i].pad,
                  KIND_TEXT[kinds[i]]);
    pinsOk = false;
  }
  if (pinsOk) Serial.println("PASS  no other header pin is on a rail or GND");
}

// Drive each pin low in turn: any other pin that follows it is joined to it.
void checkJoins() {
  bool joined = false;
  setAll(INPUT_PULLUP);
  for (int i = 0; i < NPINS; i++) {
    if (kinds[i] == ON_GND || kinds[i] == ON_LIVE_RAIL) continue;
    if (kinds[i] == ON_VEXT && !canPullLow(PINS[i].gpio)) continue;
    pinMode(PINS[i].gpio, OUTPUT);
    digitalWrite(PINS[i].gpio, LOW);
    delay(2);
    for (int j = i + 1; j < NPINS; j++) {
      if (kinds[j] == ON_GND || digitalRead(PINS[j].gpio) != LOW) continue;
      Serial.printf("FAIL  GPIO %d (%s) and GPIO %d (%s) are joined\n", PINS[i].gpio, PINS[i].pad,
                    PINS[j].gpio, PINS[j].pad);
      joined = true;
    }
    pinMode(PINS[i].gpio, INPUT_PULLUP);
  }
  if (joined) pinsOk = false;
  else Serial.println("PASS  no two header pins are joined");
}

void draw() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x12_tr);
  display.drawStr(0, 10, "Hot tub wiring");
  display.drawStr(0, 23, pullupOk ? "Pull-up: OK" : "Pull-up: FAIL");
  display.drawStr(0, 36, pinsOk ? "Other pins: OK" : "Other pins: FAIL");
  display.drawStr(0, 49, buttonText);
  display.drawStr(0, 62, probeText);
  display.sendBuffer();
}

// Runs every 2 s: read a probe if there is one, otherwise flip DQ for the meter.
void probeTick() {
  static bool holdLow = false;
  static bool hadLine = true;
  pinMode(PIN_DQ, INPUT);
  delay(2);
  bool lineHigh = digitalRead(PIN_DQ);
  Reading r = sensorRead();
  if (r.temp_cC != INT16_MIN) {
    Serial.printf("Probe %s  %.2f C\n", r.detail, r.temp_cC / 100.0f);
    snprintf(probeText, sizeof probeText, "Probe: %.2f C", r.temp_cC / 100.0f);
    return;
  }
  if (strcmp(r.detail, "no probe found") != 0) Serial.printf("Probe %s\n", r.detail);
  snprintf(probeText, sizeof probeText, lineHigh ? "Probe: none yet" : "DQ held LOW");
  if (lineHigh != hadLine) Serial.printf("DQ went %s with nothing driving it\n", lineHigh ? "HIGH" : "LOW");
  hadLine = lineHigh;
  holdLow = !holdLow;
  if (holdLow && pullupOk) {
    pinMode(PIN_DQ, OUTPUT);
    digitalWrite(PIN_DQ, LOW);
  }
}

void watchButton() {
  static int presses = 0;
  for (int i = 0; i < NPINS; i++) {
    if (PINS[i].gpio == PIN_DQ || kinds[i] != FLOATING) continue;
    bool low = digitalRead(PINS[i].gpio) == LOW;
    if (low && !wasLow[i]) {
      if (PINS[i].gpio == PIN_BUTTON) {
        Serial.printf("PASS  button: press %d seen on GPIO %d\n", ++presses, PIN_BUTTON);
        snprintf(buttonText, sizeof buttonText, "Button: OK x%d", presses);
      } else {
        Serial.printf("FAIL  button: press seen on GPIO %d (%s), expected GPIO %d\n", PINS[i].gpio,
                      PINS[i].pad, PIN_BUTTON);
        snprintf(buttonText, sizeof buttonText, "Button: on GPIO %d", PINS[i].gpio);
      }
      draw();
    }
    wasLow[i] = low;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_VEXT, OUTPUT);
  Serial.println("\n=== Hot tub carrier wiring check ===");
  classify();
  checkPullup();
  checkOtherPins();
  checkJoins();
  Serial.printf("RESULT %s\n", pullupOk && pinsOk ? "PASS, now press the button" : "FAIL, see above");
  setAll(INPUT_PULLUP);
  pinMode(PIN_DQ, INPUT);
  display.begin();
  draw();
}

void loop() {
  static uint32_t lastTick = 0;
  watchButton();
  if (millis() - lastTick >= 2000) {
    lastTick = millis();
    probeTick();
    draw();
  }
  delay(20);
}

// Battery-sense test for Heltec WiFi LoRa 32 V3.x boards.
//
// Works out which GPIO37 (ADC_Ctrl) level connects the battery divider,
// for boards whose revision mark is unreadable.
//
// Connect a LiPo, then USB, open the serial monitor at 115200 baud.
// Whichever line reads 3.0-4.3 V is the enable level:
//   LOW  -> V3 / V3.1 behaviour: build without HELTEC_V32
//   HIGH -> V3.2 behaviour:      build with   -D HELTEC_V32

const int VBAT_PIN = 1;   // battery divider output (390k / 100k)
const int ADC_CTRL = 37;  // divider enable
const float DIVIDER = 4.9f;

float readVbat(int level) {
  pinMode(ADC_CTRL, OUTPUT);
  digitalWrite(ADC_CTRL, level);
  delay(50);
  uint32_t mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(VBAT_PIN);
  pinMode(ADC_CTRL, INPUT);  // release the divider
  return (mv / 16.0f) * DIVIDER / 1000.0f;
}

void setup() {
  Serial.begin(115200);
  delay(2000);
}

void loop() {
  float low = readVbat(LOW);
  float high = readVbat(HIGH);
  Serial.printf("GPIO37 LOW: %.2f V   GPIO37 HIGH: %.2f V   -> ", low, high);
  bool lowOk = low > 3.0f && low < 4.3f;
  bool highOk = high > 3.0f && high < 4.3f;
  if (lowOk && !highOk) Serial.println("enable LOW: no flag (V3 / V3.1)");
  else if (highOk && !lowOk) Serial.println("enable HIGH: use -D HELTEC_V32");
  else if (lowOk && highOk) Serial.println("both plausible: divider not switched, either works");
  else Serial.println("neither plausible: is the LiPo connected?");
  delay(2000);
}

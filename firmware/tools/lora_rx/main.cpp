// LoRa bench receiver for Heltec WiFi LoRa 32 V3.x: listens with the settings
// from docs/03-radio.md, decodes protocol frames (docs/04-protocol.md) and
// shows each with RSSI and SNR, counting gaps in the sequence number.
#include <Arduino.h>
#include <RadioLib.h>
#include <U8g2lib.h>
#include <Wire.h>
#include "../../common/lora_frame.h"
#include "../../common/sleep_button.h"

const int PIN_VEXT = 36;  // LOW = switched 3.3 V rail on (powers the OLED)
const int PIN_SDA = 17;
const int PIN_SCL = 18;
const int PIN_RST = 21;

// SX1262 pins from docs/02-wiring.md: NSS, DIO1, RST, BUSY.
SX1262 radio = new Module(8, 14, 12, 13);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, PIN_RST, PIN_SCL, PIN_SDA);

uint32_t received = 0;
uint32_t missed = 0;
int32_t lastSeq = -1;
volatile bool packetReady = false;

void IRAM_ATTR onPacket() { packetReady = true; }

void show(const char* l1, const char* l2, const char* l3, const char* l4) {
  display.clearBuffer();
  display.setFont(u8g2_font_helvB12_tr);
  display.drawStr(0, 14, l1);
  display.setFont(u8g2_font_6x12_tr);
  display.drawStr(0, 30, l2);
  display.drawStr(0, 46, l3);
  display.drawStr(0, 60, l4);
  display.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PRG, INPUT_PULLUP);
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
    show("RX FAILED", msg, "", "");
    while (true) delay(1000);
  }
  Serial.println("RX ready: 869.525 MHz SF9 BW125");
  radio.setPacketReceivedAction(onPacket);
  radio.startReceive();
  show("LoRa RX", "listening...", "", "");
}

void loop() {
  if (prgLongPressed()) {
    radio.sleep();
    show("Sleeping", "press PRG to wake", "", "");
    delay(800);
    display.setPowerSave(1);
    deepSleepUntilPrg();
  }
  if (!packetReady) {
    delay(20);
    return;
  }
  packetReady = false;

  lora_frame_t f;
  int16_t state = radio.readData((uint8_t*)&f, sizeof f);
  size_t len = radio.getPacketLength();
  float rssi = radio.getRSSI(), snr = radio.getSNR();
  radio.startReceive();

  if (state == RADIOLIB_ERR_CRC_MISMATCH) {
    Serial.println("rx CRC error");
    show("LoRa RX", "CRC error", "", "");
    return;
  }
  if (state != RADIOLIB_ERR_NONE || len != sizeof f || f.magic != FRAME_MAGIC ||
      f.version != FRAME_VERSION ||
      crc16_ccitt((const uint8_t*)&f, sizeof f - 2) != f.crc16) {
    Serial.printf("rx rejected (%u bytes)\n", (unsigned)len);
    show("LoRa RX", "bad frame", "", "");
    return;
  }
  received++;
  // Frames from a restarted sender reset seq; only count forward gaps.
  if (lastSeq >= 0 && f.seq > lastSeq + 1) missed += f.seq - lastSeq - 1;
  lastSeq = f.seq;

  char l2[32], l3[32], l4[32];
  snprintf(l2, sizeof l2, "#%u %.1fC %.2fV", f.seq, f.temp_cC / 100.0f, f.batt_mV / 1000.0f);
  snprintf(l3, sizeof l3, "RSSI %.0f SNR %.1f", rssi, snr);
  snprintf(l4, sizeof l4, "got %lu missed %lu", (unsigned long)received, (unsigned long)missed);
  Serial.printf("rx node=%u seq=%u temp=%.2f batt=%umV flags=0x%02X boots=%u %s\n",
                f.node_id, f.seq, f.temp_cC / 100.0f, f.batt_mV, f.flags,
                f.boot_count, l3);
  show("LoRa RX", l2, l3, l4);
}

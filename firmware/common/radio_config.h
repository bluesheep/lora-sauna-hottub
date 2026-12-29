// LoRa settings from docs/03-radio.md, shared by every unit.
#pragma once
#include <stdint.h>

const float    RADIO_FREQ_MHZ = 869.525;
const float    RADIO_BW_KHZ = 125.0;
const uint8_t  RADIO_SF = 9;
const uint8_t  RADIO_CR = 5;        // 4/5
const uint8_t  RADIO_SYNC = 0x12;   // private network
const int8_t   RADIO_POWER_DBM = 14;
const uint16_t RADIO_PREAMBLE = 8;
const float    RADIO_TCXO_V = 1.8;

// SX1262 pins from docs/02-wiring.md: NSS, DIO1, RST, BUSY.
const int RADIO_NSS = 8, RADIO_DIO1 = 14, RADIO_RST = 12, RADIO_BUSY = 13;

// Reading and session history on LittleFS (the 1.5 MB "spiffs" partition).
//
//   /r/YYYYMMDD.bin  every frame heard that day (UTC), 12 bytes each
//   /sessions.bin    one record per finished logger session, 26 bytes each
//
// A logger running 12 h a day adds about 9 KB a day, so the partition holds
// months. Past 85% full the oldest days are deleted; sessions are kept longer.
// Nothing is written until NTP has set the clock: a record needs a date.
#pragma once
#include <functional>
#include <stddef.h>
#include <stdint.h>

struct __attribute__((packed)) Sample {
  uint32_t t;  // unix time the hub heard it
  uint8_t node;
  uint8_t flags;
  int16_t temp_cC;  // INT16_MIN = no reading
  uint16_t batt_mV;
  int8_t rssi;  // dBm
  int8_t snr;   // dB
};

enum { END_OFF = 0, END_LOST = 1 };  // session-ending frame, or went quiet

struct __attribute__((packed)) SessionRec {
  uint32_t start, end;  // unix time of the first and last frame
  uint32_t readyAt;     // first frame at or over the ready temperature, 0 = never
  uint8_t node;
  uint8_t endReason;
  int16_t startC, peakC;  // degC x 100, INT16_MIN = no reading
  uint16_t startMv, endMv;
  uint16_t frames, missed;
};

static_assert(sizeof(Sample) == 12, "sample must be 12 bytes");
static_assert(sizeof(SessionRec) == 26, "session record must be 26 bytes");

bool historyBegin();
void historyAdd(const Sample& s);
void historyAddSession(const SessionRec& r);
// Every sample with t >= from, oldest first.
void historyEach(uint32_t from, const std::function<void(const Sample&)>& fn);
// The newest max sessions, newest first.
void historyEachSession(int max, const std::function<void(const SessionRec&)>& fn);
size_t historyUsedBytes();
size_t historyTotalBytes();

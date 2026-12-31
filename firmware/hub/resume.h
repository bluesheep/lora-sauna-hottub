// Rebuilds a logger session from its recorded readings, so a hub restart (an
// update, a power cut) does not lose the summary of one that was running.
// No Arduino code in here, so tools/resume_test can run it on a computer.
#pragma once
#include <stdint.h>
#include <vector>
#include "history.h"

struct Resumed {
  SessionRec s;
  std::vector<Sample> samples;  // the ones it was built from
  bool lowBattery;              // the low-battery flag was seen
};

// samples: one logger's, oldest first. after: the end of its last session on
// file; only later readings count, and none before from or before a
// session-ending one. False if that leaves nothing.
bool rebuildSession(const std::vector<Sample>& samples, uint32_t after, uint32_t from, float readyC,
                    Resumed& out);

// The earliest a session can have begun if its logger says hoursLeft at now.
uint32_t earliestStart(uint32_t now, uint8_t hoursLeft);

// Frames missed between two heard at a and b; loggers send one a minute.
uint16_t missedBetween(uint32_t a, uint32_t b);

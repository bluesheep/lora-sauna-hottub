#include "resume.h"
#include <math.h>
#include "../common/lora_frame.h"

const uint32_t SESSION_HOURS = 12;
const uint32_t SLACK_S = 30 * 60;  // the logger's clock drifts a few percent

uint32_t earliestStart(uint32_t now, uint8_t hoursLeft) {
  // hoursLeft is rounded up, and is 0 in a session-ending frame.
  uint32_t hours = hoursLeft > SESSION_HOURS ? 1 : SESSION_HOURS + 1 - hoursLeft;
  return now - hours * 3600 - SLACK_S;
}

bool rebuildSession(const std::vector<Sample>& samples, uint32_t after, uint32_t from, float readyC,
                    Resumed& out) {
  out.samples.clear();
  for (const Sample& x : samples) {
    if (x.flags & FLAG_SESSION_END) out.samples.clear();
    else if (x.t > after && x.t >= from) out.samples.push_back(x);
  }
  if (out.samples.empty()) return false;

  const Sample& first = out.samples.front();
  const Sample& last = out.samples.back();
  SessionRec& s = out.s;
  s = {};
  s.start = first.t;
  s.end = last.t;
  s.node = first.node;
  s.startC = s.peakC = first.temp_cC;
  s.startMv = first.batt_mV;
  s.endMv = last.batt_mV;
  s.frames = out.samples.size();
  out.lowBattery = false;
  uint32_t before = first.t;
  for (const Sample& x : out.samples) {
    // Sequence numbers are not recorded, so count the minutes with nothing heard.
    s.missed += missedBetween(before, x.t);
    before = x.t;
    if (x.flags & FLAG_LOW_BATTERY) out.lowBattery = true;
    if (x.temp_cC == INT16_MIN) continue;
    if (s.peakC == INT16_MIN || x.temp_cC > s.peakC) s.peakC = x.temp_cC;
    if (!s.readyAt && x.temp_cC / 100.0f >= readyC) s.readyAt = x.t;
  }
  return true;
}

uint16_t missedBetween(uint32_t a, uint32_t b) {
  int n = lroundf((b - a) / 60.0f) - 1;
  return n > 0 ? n : 0;
}

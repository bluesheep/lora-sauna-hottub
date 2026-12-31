// Checks hub/resume.cpp on a computer. From firmware/:
//   c++ -std=c++17 -o /tmp/resume_test tools/resume_test/test.cpp hub/resume.cpp && /tmp/resume_test
// With a file of "seconds temp mV flags" lines, prints the session rebuilt from it.
#include <stdio.h>
#include "../../common/lora_frame.h"
#include "../../hub/resume.h"

static int failed = 0;
static void check(bool ok, const char* what) {
  printf("%s  %s\n", ok ? "pass" : "FAIL", what);
  failed += !ok;
}

static std::vector<Sample> run(uint32_t start, int mins, int16_t c0, int16_t step) {
  std::vector<Sample> v;
  for (int i = 0; i < mins; i++)
    v.push_back({start + i * 60, NODE_HOTTUB, 0, (int16_t)(c0 + i * step), (uint16_t)(4000 - i), -70, 9});
  return v;
}

int main(int argc, char** argv) {
  Resumed r;
  if (argc == 2) {
    std::vector<Sample> v;
    FILE* f = fopen(argv[1], "r");
    if (!f) return perror(argv[1]), 1;
    unsigned t, mv, flags;
    float c;
    while (fscanf(f, "%u %f %u %u", &t, &c, &mv, &flags) == 4)
      v.push_back({t, NODE_HOTTUB, (uint8_t)flags, (int16_t)(c * 100 + 0.5f), (uint16_t)mv, 0, 0});
    fclose(f);
    if (!rebuildSession(v, 0, 0, 40, r)) return puts("no session"), 1;
    printf("start %u end %u startC %.2f peak %.2f frames %u missed %u readyAt %u\n", r.s.start, r.s.end,
           r.s.startC / 100.0, r.s.peakC / 100.0, r.s.frames, r.s.missed, r.s.readyAt);
    return 0;
  }
  const uint32_t T = 1798700000;
  std::vector<Sample> v = run(T, 180, 3000, 10);  // 30 to 47.9 C, one a minute for 3 h
  uint32_t now = v.back().t + 60;
  bool ok = rebuildSession(v, 0, earliestStart(now, 9), 40, r);
  check(ok && r.s.start == T && r.s.end == v.back().t && r.s.frames == 180 && r.s.missed == 0, "whole session kept");
  check(r.s.startC == 3000 && r.s.peakC == 4790 && r.s.readyAt == T + 100 * 60, "start, peak and ready time kept");

  now += 40 * 60;  // hub away for 40 min
  ok = rebuildSession(v, 0, earliestStart(now, 9), 40, r);
  check(ok && r.s.start == T && missedBetween(r.s.end, now) == 40, "hub away 40 min: same session, 40 missed");
  check(!rebuildSession(v, 0, earliestStart(now + 5 * 3600, 12), 40, r), "logger restarted while the hub was away: not resumed");
  check(!rebuildSession(v, v.back().t, 0, 40, r), "session already on file: not repeated");

  std::vector<Sample> w = run(T, 10, 2000, 0);
  w.back().flags = FLAG_SESSION_END;
  check(!rebuildSession(w, 0, 0, 40, r), "ended session: nothing to resume");
  for (const Sample& x : run(T + 1200, 5, 2500, 0)) w.push_back(x);
  ok = rebuildSession(w, 0, 0, 40, r);
  check(ok && r.s.start == T + 1200 && r.s.frames == 5, "only the readings after the last ending");

  w = run(T, 5, 2000, 0);
  w[0].temp_cC = INT16_MIN;
  w[3].flags = FLAG_LOW_BATTERY;
  ok = rebuildSession(w, 0, 0, 40, r);
  check(ok && r.s.startC == INT16_MIN && r.s.peakC == 2000 && r.lowBattery, "sensor fault and low battery carried over");
  check(earliestStart(now, 0) == now - 13 * 3600 - 1800, "ending frame: any session of the last 12 h");
  printf(failed ? "%d FAILED\n" : "all passed\n", failed);
  return failed != 0;
}

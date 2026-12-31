// Checks hub/predict.cpp on a computer. From firmware/:
//   c++ -std=c++17 -o /tmp/predict_test tools/predict_test/test.cpp hub/predict.cpp && /tmp/predict_test
// With a file of "seconds temp" lines and a target, it instead replays a real
// session: at each reading, the predicted and actual minutes to the target.
//   /tmp/predict_test readings.txt hottub|sauna 18
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <random>
#include <vector>
#include "../../hub/predict.h"

struct R { uint32_t t; float c; };
static int failed = 0;
static void check(bool ok, const char* what) {
  printf("%s  %s\n", ok ? "pass" : "FAIL", what);
  failed += !ok;
}

static int replay(const char* file, bool sauna, float target) {
  std::vector<R> rows;
  FILE* f = fopen(file, "r");
  if (!f) return perror(file), 1;
  R r;
  while (fscanf(f, "%u %f", &r.t, &r.c) == 2) rows.push_back(r);
  fclose(f);
  uint32_t hit = 0;
  for (R& x : rows) if (!hit && x.c >= target) hit = x.t;
  Predictor p(sauna ? PREDICT_SAUNA : PREDICT_HOTTUB);
  for (R& x : rows) {
    if (hit && x.t >= hit) break;
    p.add(x.t, x.c);
    uint32_t s;
    PredictState st = p.predict(target, s);
    printf("%4u min %6.2f C  ", (x.t - rows[0].t) / 60, x.c);
    if (st == PREDICT_OK) printf("predicted %5.0f", s / 60.0);
    else printf("%15s", st == PREDICT_WAIT ? "wait" : "flat");
    if (hit) printf("  actual %5.0f", (hit - x.t) / 60.0);
    printf("\n");
  }
  return 0;
}

int main(int argc, char** argv) {
  if (argc == 4) return replay(argv[1], !strcmp(argv[2], "sauna"), atof(argv[3]));
  uint32_t s = 0;
  {
    Predictor p(PREDICT_HOTTUB);
    for (int i = 0; i < 5; i++) p.add(i * 60, 20 + i * 0.1f);
    check(p.predict(40, s) == PREDICT_WAIT, "too few readings: wait");
  }
  {
    Predictor p(PREDICT_HOTTUB);
    for (int i = 0; i <= 60; i++) p.add(i * 60, roundf((20 + i * 0.13f) * 8) / 8);
    bool ok = p.predict(40, s) == PREDICT_OK;
    float want = (40 - 27.8f) / 0.13f;
    check(ok && fabsf(s / 60.0f - want) < 5, "tub at 0.13 C/min in 0.125 C steps: within 5 min of 94");
    for (int i = 61; i <= 75; i++) p.add(i * 60, 38 + (i - 61) * 0.13f);
    ok = p.predict(40, s) == PREDICT_OK;
    check(ok && s / 60.0f < 5, "tub stirred up 10 C: the jump is not taken as heating");
  }
  {
    Predictor p(PREDICT_HOTTUB);
    for (int i = 0; i <= 30; i++) p.add(i * 60, i % 3 ? 7.5f : 7.375f);
    check(p.predict(40, s) == PREDICT_FLAT, "tub not heating: flat");
    for (int i = 31; i <= 60; i++) p.add(i * 60, 39 - i * 0.05f);
    check(p.predict(40, s) == PREDICT_FLAT, "tub cooling: flat");
  }
  {
    Predictor p(PREDICT_HOTTUB);
    for (int i = 0; i <= 20; i++) p.add(i * 60, 7.5f + i * i * 0.004f);
    check(p.predict(40, s) == PREDICT_WAIT, "tub still picking up: wait");
  }
  // Sauna warming from 15 C towards a plateau, 0.15 C of noise, 100 runs each.
  for (float plateau : {95.0f, 74.0f}) {
    std::mt19937 rng(1);
    std::normal_distribution<float> noise(0, 0.15f);
    const float k = 0.03f;
    float want = logf((plateau - 15) / (plateau - 80)) / k, worst = 0;
    int bad = 0, okCount = 0;
    for (int run = 0; run < 100; run++) {
      Predictor p(PREDICT_SAUNA);
      for (int i = 0; i <= 30; i++) p.add(i * 60, plateau - (plateau - 15) * expf(-k * i) + noise(rng));
      if (p.predict(80, s) == PREDICT_OK) {
        okCount++;
        float err = fabsf(s / 60.0f - (want - 30));
        if (err > worst) worst = err;
        bad += err > 10;
      }
    }
    if (plateau > 80) {
      printf("      sauna: %.0f min to go, worst error %.1f, answered %d of 100\n", want - 30, worst, okCount);
      check(okCount >= 95 && bad <= 5, "sauna that slows: within 10 min, 30 min in");
    } else {
      printf("      sauna levelling off at 74 C: %d of 100 gave a time\n", okCount);
      check(okCount <= 5, "sauna that will not reach 80 C: no time given");
    }
  }
  printf(failed ? "%d FAILED\n" : "all passed\n", failed);
  return failed != 0;
}

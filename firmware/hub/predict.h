// Predicts when a logger reaches its ready temperature, from its latest readings.
// No Arduino code in here, so tools/predict_test can run it on a computer.
//
// The rate is a straight-line fit over the last few minutes. A sauna slows down
// as it heats, so its slowing is measured too and carried on to the target. A hot
// tub's rate is too small against the probe's 0.125 C steps for that, so its
// rate is taken as steady.
#pragma once
#include <stdint.h>

struct PredictTuning {
  uint32_t windowS;  // fit readings this recent
  float jumpC;       // a change per minute no heater makes: stirring, or a door opened
  float minRate;     // C per minute; slower than this is not heating
  bool slows;        // carry the slowing on to the target
};

const PredictTuning PREDICT_HOTTUB = {20 * 60, 1.0f, 0.02f, false};
const PredictTuning PREDICT_SAUNA = {20 * 60, 6.0f, 0.2f, true};

enum PredictState {
  PREDICT_WAIT,  // too few readings since the start or the last jump, or heating still picking up
  PREDICT_FLAT,  // not rising, levelling off below the target, or over 12 h away
  PREDICT_OK,
};

class Predictor {
 public:
  explicit Predictor(const PredictTuning& t) : tune(t) {}
  void reset() { n = 0; }
  // t: seconds on any steady clock.
  void add(uint32_t t, float c);
  // On PREDICT_OK, seconds is the time from the last reading to the target.
  PredictState predict(float targetC, uint32_t& seconds) const;

 private:
  static const int MAX = 32;
  struct Point {
    uint32_t t;
    float c;
  };
  float rate(int from, int to, float& midC) const;
  PredictTuning tune;
  Point p[MAX];  // oldest first
  int n = 0;
};

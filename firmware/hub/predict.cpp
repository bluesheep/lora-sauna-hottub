#include "predict.h"
#include <math.h>
#include <string.h>

const int MIN_POINTS = 8;
const uint32_t MIN_SPAN_S = 8 * 60;
const float MAX_MINUTES = 12 * 60;  // a logger session is 12 h
const float PICKING_UP = 1.4f;      // newer half this much faster: heating is still getting going
const float LEVELLING = 0.15f;      // rate at the target under this share of now's: may never get there

void Predictor::add(uint32_t t, float c) {
  if (n) {
    float minutes = (t - p[n - 1].t) / 60.0f;
    if (fabsf(c - p[n - 1].c) > tune.jumpC * fmaxf(minutes, 1)) n = 0;
  }
  int drop = 0;
  while (drop < n && t - p[drop].t > tune.windowS) drop++;
  if (n - drop == MAX) drop++;
  n -= drop;
  memmove(p, p + drop, n * sizeof p[0]);
  p[n++] = {t, c};
}

// Least-squares slope of points from..to-1 in C per minute, and their mean temperature.
float Predictor::rate(int from, int to, float& midC) const {
  float count = to - from, st = 0, sc = 0, stt = 0, stc = 0;
  for (int i = from; i < to; i++) {
    float m = (p[i].t - p[from].t) / 60.0f;
    st += m;
    sc += p[i].c;
    stt += m * m;
    stc += m * p[i].c;
  }
  midC = sc / count;
  float d = count * stt - st * st;
  return d > 0 ? (count * stc - st * sc) / d : 0;
}

PredictState Predictor::predict(float targetC, uint32_t& seconds) const {
  if (n < MIN_POINTS || p[n - 1].t - p[0].t < MIN_SPAN_S) return PREDICT_WAIT;
  float midC;
  float r = rate(0, n, midC);
  if (r < tune.minRate) return PREDICT_FLAT;
  float c1, c2;
  float r1 = rate(0, n / 2, c1), r2 = rate(n / 2, n, c2);
  if (r2 > r1 * PICKING_UP) return PREDICT_WAIT;
  // Where the fitted line is now, so one noisy reading does not move the answer.
  float meanAge = 0;
  for (int i = 0; i < n; i++) meanAge += (p[n - 1].t - p[i].t) / 60.0f / n;
  float nowC = midC + r * meanAge;
  float left = targetC - nowC;
  if (left <= 0) {
    seconds = 0;
    return PREDICT_OK;
  }
  float minutes = left / r;
  if (tune.slows) {
    // k: how much the rate falls per degree gained, as in Newton's law of heating.
    float k = c2 > c1 ? (r1 - r2) / (c2 - c1) : 0;
    if (k > 1e-4f) {
      float rNow = r - k * (nowC - midC), rEnd = r - k * (targetC - midC);
      if (rNow <= 0 || rEnd < rNow * LEVELLING) return PREDICT_FLAT;
      minutes = logf(rNow / rEnd) / k;
    }
  }
  if (minutes > MAX_MINUTES) return PREDICT_FLAT;
  seconds = lroundf(minutes * 60);
  return PREDICT_OK;
}

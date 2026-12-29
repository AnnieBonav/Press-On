// Heart rate from the infrared signal. No Arduino code here, so it can be tested on a computer.
#pragma once
#include <stdint.h>

class PulseDetector {
 public:
  static const int kRate = 100;  // samples per second
  float wave = 0;                // filtered pulse, for plotting
  int bpm = 0;                   // 0 until there are enough steady beats

  void reset() { *this = PulseDetector(); }

  // Call once per sample.
  void add(uint32_t ir) {
    if (n_ == 0) baseline_ = ir;
    n_++;
    // Two passes against slow drift (pressure, breathing), then one against fast noise.
    baseline_ += 0.04f * (ir - baseline_);
    float level = ir - baseline_;
    drift_ += 0.04f * (level - drift_);
    smooth_ += 0.2f * ((level - drift_) - smooth_);
    wave = -smooth_;  // more blood means less light back

    if (n_ < kRate * 3) return;  // let the filters settle
    peak_ *= 0.995f;
    if (wave > peak_) peak_ = wave;

    uint32_t since = n_ - lastBeat_;
    if (armed_ && wave > 0.5f * peak_ && since > kRate * 3 / 10) {  // at most 200 bpm
      armed_ = false;
      if (lastBeat_ && since < kRate * 2) store(since);  // at least 30 bpm
      else count_ = bpm = 0;
      lastBeat_ = n_;
    }
    if (wave < 0) armed_ = true;
    if (lastBeat_ && since > kRate * 3) count_ = bpm = 0;  // signal lost
  }

 private:
  static const int kBeats = 5;
  float baseline_ = 0, drift_ = 0, smooth_ = 0, peak_ = 0;
  uint32_t n_ = 0, lastBeat_ = 0;
  uint32_t gaps_[kBeats] = {0};
  int count_ = 0;
  bool armed_ = false;

  // Median of the last gaps, so one false beat does not move the number.
  void store(uint32_t gap) {
    gaps_[count_++ % kBeats] = gap;
    if (count_ < kBeats) return;
    uint32_t s[kBeats];
    for (int i = 0; i < kBeats; i++) {
      int j = i;
      while (j > 0 && s[j - 1] > gaps_[i]) { s[j] = s[j - 1]; j--; }
      s[j] = gaps_[i];
    }
    bpm = (60 * kRate + s[kBeats / 2] / 2) / s[kBeats / 2];
  }
};

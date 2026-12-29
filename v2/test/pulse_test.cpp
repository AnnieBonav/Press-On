// Fake finger signal with breathing drift and noise. Run from v2/:
//   g++ -Ipress_on_v2 test/pulse_test.cpp -o /tmp/pulse_test && /tmp/pulse_test
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "pulse.h"

int main() {
  const double TAU = 6.283185307179586;
  const int rates[] = {45, 60, 75, 100, 150, 180};
  int failed = 0;
  srand(1);
  for (int bpm : rates) {
    PulseDetector p;
    for (int i = 0; i < 3000; i++) {
      double t = i / (double)PulseDetector::kRate, f = bpm / 60.0;
      p.add(100000 - 800 * sin(TAU * f * t) - 200 * sin(2 * TAU * f * t) +
            1500 * sin(TAU * 0.25 * t) + rand() % 100 - 50);
    }
    bool ok = std::abs(p.bpm - bpm) <= 3;
    failed += !ok;
    printf("%3d bpm -> %3d %s\n", bpm, p.bpm, ok ? "ok" : "FAIL");
  }
  return failed;
}

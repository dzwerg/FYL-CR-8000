#pragma once
#include "engine.hpp"
#include "patterns.hpp"

// Parameter order shared with DPF presets.
struct Instrument {
  Engine e;
  int bank = -1;
  Instrument() {
    e.bpm = 116;
    e.swing = .08f;
    set(58, 1);
  }
  void set(int i, float x) {
    if (i < 0 || i >= 65 || !__builtin_isfinite(x))
      return;
    if (i < 56) {
      auto &c = e.v[i / 4];
      switch (i % 4) {
      case 0:
        c.gain = x;
        break;
      case 1:
        c.pan = x;
        break;
      case 2:
        c.tune = x;
        break;
      case 3:
        c.length = x;
        break;
      }
    } else if (i == 56)
      e.modern = x >= .5f;
    else if (i == 57) {
      if (x < .5f)
        e.playing = false;
      else if (!e.playing)
        e.start();
    } else if (i == 58) {
      int b = int(x + .5f) - 1;
      if (b != bank && b >= 0 && b < 5) {
        bank = b;
        for (int j = 0; j < 16; j++)
          e.pattern[j] = factoryRow(b, j);
      }
    } else {
      float *fields[] = {&e.bpm,  &e.swing, &e.tolerance,
                         &e.wear, &e.hum,   &e.sag};
      *fields[i - 59] = x;
    }
  }
  static int defaultNote(int voice) {
    constexpr int notes[] = {36, 38, 45, 50, 64, 63, 62,
                             56, 75, 37, 49, 42, 46, 39};
    return notes[voice];
  }
  void note(int n, int velocity) {
    if (velocity > 0)
      for (int j = 0; j < 14; j++)
        if (defaultNote(j) == n)
          e.hit(j, velocity / 127.f);
  }
  void silence() {
    for (auto &c : e.v) {
      c.env = 0;
      c.repeat = 0;
    }
  }
};

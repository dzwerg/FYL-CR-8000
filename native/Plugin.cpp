#include "../engine.hpp"
#include "../patterns.hpp"
#include "DistrhoPlugin.hpp"
#include <cstdio>
START_NAMESPACE_DISTRHO
class FYL : public Plugin {
  Engine e;
  unsigned bank = 0;
  // Append new parameters after the original 57 host IDs.
  enum { Play = 57, Pattern, Tempo, Swing, Tolerance, Age, Hum, Supply, Count };
  void select(unsigned b) {
    bank = b;
    for (unsigned i = 0; i < 16; ++i)
      e.pattern[i] = factoryRow(b, i);
  }
  static float Engine::*control(uint32_t i) {
    static float Engine::*const fields[] = {&Engine::bpm,       &Engine::swing,
                                            &Engine::tolerance, &Engine::wear,
                                            &Engine::hum,       &Engine::sag};
    return fields[i - Tempo];
  }

public:
  FYL() : Plugin(Count, 0, 0) {
    select(0);
    e.bpm = 116;
    e.swing = .08f;
  }
  const char *getLabel() const override { return "FYLCR8000"; }
  const char *getMaker() const override { return DISTRHO_PLUGIN_BRAND; }
  const char *getLicense() const override { return "Freeware"; }
  uint32_t getVersion() const override { return d_version(0, 2, 0); }
  void initParameter(uint32_t i, Parameter &p) override {
    if (i >= Play) {
      const char *labels[] = {"Sequencer", "Pattern", "Tempo", "Swing",
                              "Tolerance", "Age",     "Hum",   "Supply"};
      p.name = labels[i - Play];
      p.symbol = labels[i - Play];
      p.hints = kParameterIsAutomatable;
      if (i == Play)
        p.hints |= kParameterIsBoolean;
      if (i == Pattern)
        p.hints |= kParameterIsInteger;
      if (i == Tempo)
        p.unit = "BPM";
      p.ranges.min = i == Tempo ? 33 : i == Pattern ? 1 : 0;
      p.ranges.max = i == Tempo ? 375 : i == Pattern ? 5 : i == Swing ? .4f : 1;
      p.ranges.def = getParameterValue(i);
      return;
    }
    const char *names[] = {"Level", "Pan", "Tone", "Decay"};
    const float mins[] = {0, -1, .5, .3}, maxs[] = {1, 1, 2, 3};
    char buf[40];
    snprintf(buf, 40, "%s %u", names[i % 4], i / 4 + 1);
    p.name = i == 56 ? "CR-8000" : buf;
    snprintf(buf, 40, "param_%u", i);
    p.symbol = buf;
    p.hints = kParameterIsAutomatable;
    if (i == 56)
      p.hints |= kParameterIsBoolean;
    p.ranges.min = mins[i % 4];
    p.ranges.max = maxs[i % 4];
    p.ranges.def = getParameterValue(i);
  }
  float getParameterValue(uint32_t i) const override {
    if (i >= Count)
      return 0;
    if (i >= Tempo)
      return e.*control(i);
    if (i == Pattern)
      return bank + 1;
    if (i == Play)
      return e.playing;
    if (i == 56)
      return e.modern;
    auto &c = e.v[i / 4];
    return i % 4 == 0   ? c.gain
           : i % 4 == 1 ? c.pan
           : i % 4 == 2 ? c.tune
                        : c.length;
  }
  void setParameterValue(uint32_t i, float x) override {
    if (i >= Count || !__builtin_isfinite(x))
      return;
    if (i >= Tempo) {
      e.*control(i) = x;
      return;
    }
    if (i == Pattern) {
      if (x >= 1 && x <= 5)
        select(unsigned(x + .5f) - 1);
      return;
    }
    if (i == Play) {
      if (x >= .5f) {
        if (!e.playing)
          e.start();
      } else
        e.playing = false;
      return;
    }
    if (i == 56)
      e.modern = x >= .5f;
    if (i >= 56)
      return;
    auto &c = e.v[i / 4];
    (i % 4 == 0   ? c.gain
     : i % 4 == 1 ? c.pan
     : i % 4 == 2 ? c.tune
                  : c.length) = x;
  }
  void activate() override {
    e.sr = getSampleRate();
    if (e.playing)
      e.start();
    for (auto &c : e.v) {
      c.env = 0;
      c.repeat = 0;
    }
  }
  void run(const float **, float **out, uint32_t frames,
           const MidiEvent *events, uint32_t count) override {
    static const int notes[] = {36, 38, 45, 50, 64, 63, 62,
                                56, 75, 37, 49, 42, 46, 39};
    uint32_t j = 0;
    for (uint32_t f = 0; f < frames; f++) {
      while (j < count && events[j].frame <= f) {
        auto &m = events[j++];
        if (m.size == 3 && (m.data[0] & 240) == 144 && m.data[2])
          for (int i = 0; i < 14; i++)
            if (m.data[1] == notes[i])
              e.hit(i, m.data[2] / 127.f);
      }
      e.sample(out[0][f], out[1][f]);
    }
  }
};
Plugin *createPlugin() { return new FYL; }
END_NAMESPACE_DISTRHO

#include "../engine.hpp"
#include "DistrhoPlugin.hpp"
#include <cstdio>
START_NAMESPACE_DISTRHO
class FYL : public Plugin {
  Engine e;

public:
  FYL() : Plugin(57, 0, 0) {}
  const char *getLabel() const override { return "FYLCR8000"; }
  const char *getMaker() const override { return DISTRHO_PLUGIN_BRAND; }
  const char *getLicense() const override { return "Freeware"; }
  uint32_t getVersion() const override { return d_version(0, 1, 0); }
  void initParameter(uint32_t i, Parameter &p) override {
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
    if (i >= 56)
      return e.modern;
    auto &c = e.v[i / 4];
    return i % 4 == 0   ? c.gain
           : i % 4 == 1 ? c.pan
           : i % 4 == 2 ? c.tune
                        : c.length;
  }
  void setParameterValue(uint32_t i, float x) override {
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

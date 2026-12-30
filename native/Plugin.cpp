#include "../instrument.hpp"
#include "../patterns.hpp"
#include "DistrhoPlugin.hpp"
#include <cstdio>
START_NAMESPACE_DISTRHO
class FYL : public Plugin, private Instrument {
  // 16-bit halves are exactly representable in a 32-bit host float.
  unsigned banks[5][16]{};
  enum {
    Play = 57,
    Pattern,
    Tempo,
    Swing,
    Tolerance,
    Age,
    Hum,
    Supply,
    Masks,
    Position = Masks + 5 * 16 * 2,
    Song,
    Length,
    Order,
    Current = Order + 32,
    Count
  };
  unsigned order[32]{0, 0, 1, 2};
  unsigned length = 4, cursor = 0;
  bool song = false, variation = false;
  int current = 0;
  void selectBank(int b) {
    current = b;
    for (int r = 0; r < 16; r++)
      e.pattern[r] = banks[b][r];
  }
  void restart() {
    cursor = 0;
    variation = false;
    selectBank(song ? int(order[0]) : bank);
  }
  static float Engine::*control(uint32_t i) {
    static float Engine::*const fields[] = {&Engine::bpm,       &Engine::swing,
                                            &Engine::tolerance, &Engine::wear,
                                            &Engine::hum,       &Engine::sag};
    return fields[i - Tempo];
  }

public:
  FYL() : Plugin(Count, 0, 0) {
    for (int b = 0; b < 5; b++)
      for (int r = 0; r < 16; r++)
        banks[b][r] = factoryRow(b, r);
  }
  const char *getLabel() const override { return "FYLCR8000"; }
  const char *getMaker() const override { return DISTRHO_PLUGIN_BRAND; }
  const char *getLicense() const override { return "Freeware"; }
  uint32_t getVersion() const override { return d_version(0, 3, 0); }
  void initParameter(uint32_t i, Parameter &p) override {
    if (i >= Song) {
      char key[32];
      snprintf(key, sizeof key, "order_%u", i >= Order ? i - Order + 1 : 0);
      p.name = p.symbol = i == Song      ? "Song"
                          : i == Length  ? "SongLength"
                          : i == Current ? "PlayingPattern"
                                         : key;
      p.hints = kParameterIsInteger |
                (i == Current ? kParameterIsOutput : kParameterIsAutomatable);
      if (i >= Order)
        p.hints |= kParameterIsHidden;
      p.ranges.min = i == Song ? 0 : 1;
      p.ranges.max = i == Song ? 1 : i == Length ? 32 : 5;
      p.ranges.def = getParameterValue(i);
      return;
    }
    if (i >= Masks) {
      char key[32];
      snprintf(key, sizeof key, "steps_%u", i - Masks);
      p.name = i == Position ? "Step" : key;
      p.symbol = i == Position ? "step" : key;
      p.hints = kParameterIsInteger | kParameterIsHidden;
      if (i == Position)
        p.hints |= kParameterIsOutput;
      else
        p.hints |= kParameterIsAutomatable;
      p.ranges.min = 0;
      p.ranges.max = i == Position ? 32 : 65535;
      p.ranges.def = getParameterValue(i);
      return;
    }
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
    if (i == Current)
      return current + 1;
    if (i >= Order)
      return order[i - Order] + 1;
    if (i == Length)
      return length;
    if (i == Song)
      return song;
    if (i == Position)
      return e.playing ? (e.step < 0 ? 1 : e.step + 1) : 0;
    if (i >= Masks) {
      unsigned j = i - Masks;
      return (banks[j / 32][j / 2 % 16] >> (16 * (j % 2))) & 65535u;
    }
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
    if (i == Position || i >= Current || !__builtin_isfinite(x))
      return;
    if (i >= Song) {
      if (x < 0 || x > 32)
        return;
      unsigned v = unsigned(x + .5f);
      if (i == Song) {
        if (song == (v != 0))
          return;
        song = v != 0;
        restart();
      } else if (i == Length && v) {
        length = v;
        cursor %= length;
      } else if (i >= Order && v >= 1 && v <= 5)
        order[i - Order] = v - 1;
      if (song && !variation)
        selectBank(order[cursor]);
      return;
    }
    if (i >= Masks) {
      if (x < 0 || x > 65535)
        return;
      unsigned j = i - Masks, shift = 16 * (j % 2);
      auto &bits = banks[j / 32][j / 2 % 16];
      bits = (bits & ~(65535u << shift)) | (unsigned(x + .5f) << shift);
      if (int(j / 32) == current)
        e.pattern[j / 2 % 16] = bits;
      return;
    }
    bool playing = e.playing;
    set(i, x);
    if (i == Pattern)
      selectBank(variation || song ? current : bank);
    if (i == Play && playing != e.playing)
      restart();
  }
  void activate() override {
    e.sr = getSampleRate();
    restart();
    if (e.playing)
      e.start();
    for (auto &c : e.v) {
      c.env = 0;
      c.repeat = 0;
    }
  }
  void run(const float **, float **out, uint32_t frames,
           const MidiEvent *events, uint32_t count) override {
    uint32_t j = 0;
    for (uint32_t f = 0; f < frames; f++) {
      while (j < count && events[j].frame <= f) {
        auto &m = events[j++];
        if (m.size == 3 && (m.data[0] & 240) == 144 && m.data[2]) {
          if (e.playing && (m.data[1] == 24 || m.data[1] == 25)) {
            variation = true;
            selectBank(m.data[1] - 21);
            e.start();
          } else
            note(m.data[1], m.data[2]);
        }
      }
      if (e.playing && e.step == 31 && e.remaining <= 0 &&
          (variation || song)) {
        if (!variation)
          cursor = (cursor + 1) % length;
        variation = false;
        selectBank(song ? int(order[cursor]) : bank);
      }
      e.sample(out[0][f], out[1][f]);
    }
  }
};
Plugin *createPlugin() { return new FYL; }
END_NAMESPACE_DISTRHO

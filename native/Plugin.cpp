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
    HostSync,
    NoteMap,
    NoteEvent = NoteMap + 14,
    MidiClock,
    Count
  };
  int clockMode = 0;
  bool paused = false, sending = false;
  double untilPulse = 0;
  void realtime(uint32_t frame, unsigned char status) {
    MidiEvent msg{};
    msg.frame = frame;
    msg.size = 1;
    msg.data[0] = status;
    writeMidiEvent(msg);
  }
  void nextPattern() {
    if (!variation && !song)
      return;
    if (!variation)
      cursor = (cursor + 1) % length;
    variation = false;
    selectBank(song ? int(order[cursor]) : bank);
  }
  void incoming(unsigned char status) {
    switch (status) {
    case 0xfa:
      restart();
      e.start();
      paused = false;
      break;
    case 0xfb:
      paused = false;
      break;
    case 0xfc:
      paused = true;
      break;
    case 0xf8:
      if (!paused) {
        if (!e.ticks && e.step == 31)
          nextPattern();
        e.pulse();
      }
    }
  }
  int mapping[14]{}, noteEvent = 0;
  bool follow = false, rolling = false;
  double expected = -1, lastTempo = 0;
  void syncBlock(uint32_t frames) {
    const auto &host = getTimePosition();
    const auto &t = host.bbt;
    if (!host.playing) {
      rolling = false;
      e.playing = false;
      return;
    }
    const double bpm = t.beatsPerMinute;
    if (bpm >= 1 && bpm <= 999)
      e.bpm = bpm;
    if (!rolling) {
      restart();
      e.start();
    } else if (lastTempo != e.bpm)
      e.remaining *= lastTempo / e.bpm;
    const double samples = e.sr * 60.0 / e.bpm;
    // DPF supplies a quarter-note timeline for x/4. Without it, follow
    // transport and tempo from the start edge only.
    if (t.valid && t.beatType == 4 && t.ticksPerBeat > 0) {
      const double beat =
          (t.bar - 1.0) * t.beatsPerBar + t.beat - 1 + t.tick / t.ticksPerBeat;
      if (beat >= 0 && beat < 1e9 &&
          (!rolling || __builtin_fabs(beat - expected) * samples > 2)) {
        variation = false;
        cursor = static_cast<unsigned>(beat / 8) % length;
        selectBank(song ? int(order[cursor]) : bank);
        const auto pair = static_cast<unsigned>(beat * 2);
        double offset = beat * 4 - pair * 2;
        int next = 2 * (pair % 16);
        double delay = 0;
        if (offset * samples / 4 > .5) {
          next++;
          delay = 1 + e.swing - offset;
          if (delay * samples / 4 < -.5) {
            next++;
            delay = 2 - offset;
          }
        }
        e.step = next - 1;
        e.remaining = delay * samples / 4;
        if (e.remaining <= .5)
          e.remaining = 0;
      }
      expected = beat + frames / samples;
    } else
      expected = -1;
    rolling = true;
    lastTempo = e.bpm;
  }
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
    for (int i = 0; i < 14; i++)
      mapping[i] = defaultNote(i);
    for (int b = 0; b < 5; b++)
      for (int r = 0; r < 16; r++)
        banks[b][r] = factoryRow(b, r);
  }
  const char *getLabel() const override { return "FYLCR8000"; }
  const char *getMaker() const override { return DISTRHO_PLUGIN_BRAND; }
  const char *getLicense() const override { return "Freeware"; }
  uint32_t getVersion() const override { return d_version(0, 3, 0); }
  void initParameter(uint32_t i, Parameter &p) override {
    if (i == MidiClock) {
      p.name = p.symbol = "MidiClock";
      p.hints = kParameterIsInteger | kParameterIsAutomatable;
      p.ranges.min = p.ranges.def = 0;
      p.ranges.max = 2;
      return;
    }
    if (i >= NoteMap) {
      char key[32];
      snprintf(key, sizeof key, "midi_note_%u", i - NoteMap + 1);
      p.name = p.symbol = i == NoteEvent ? "NoteEvent" : key;
      p.hints = kParameterIsInteger |
                (i == NoteEvent ? kParameterIsOutput | kParameterIsHidden
                                : kParameterIsAutomatable);
      p.ranges.min = 0;
      p.ranges.max = i == NoteEvent ? 65535 : 127;
      p.ranges.def = getParameterValue(i);
      return;
    }
    if (i == HostSync) {
      p.name = p.symbol = "HostSync";
      p.hints = kParameterIsBoolean | kParameterIsAutomatable;
      p.ranges.min = p.ranges.def = 0;
      p.ranges.max = 1;
      return;
    }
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
    if (i == MidiClock)
      return clockMode;
    if (i == NoteEvent)
      return noteEvent;
    if (i >= NoteMap)
      return mapping[i - NoteMap];
    if (i == HostSync)
      return follow;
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
    if (i == MidiClock) {
      if (x >= 0 && x <= 2 && int(x + .5f) != clockMode) {
        clockMode = int(x + .5f);
        paused = false;
        if (!follow && e.playing) {
          restart();
          e.start();
        }
      }
      return;
    }
    if (i >= NoteMap) {
      if (i < NoteEvent && x >= 0 && x <= 127)
        mapping[i - NoteMap] = int(x + .5f);
      return;
    }
    if (i == HostSync) {
      if (follow != (x >= .5f)) {
        follow = x >= .5f;
        rolling = false;
      }
      return;
    }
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
    if (i == Play && playing != e.playing) {
      paused = false;
      rolling = false;
      restart();
    }
  }
  void activate() override {
    rolling = false;
    paused = sending = false;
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
    const float manualTempo = e.bpm;
    const bool armed = e.playing;
    if (follow && armed)
      syncBlock(frames);
    e.external = !follow && clockMode == 1;
    const bool output = !follow && clockMode == 2 && armed;
    if (frames && output != sending) {
      realtime(0, output ? 0xfa : 0xfc);
      sending = output;
      untilPulse = 0;
    }
    uint32_t j = 0;
    for (uint32_t f = 0; f < frames; f++) {
      while (j < count && events[j].frame <= f) {
        auto &m = events[j++];
        if (e.external && armed && m.size)
          incoming(m.data[0]);
        if (m.size == 3 && (m.data[0] & 240) == 144 && m.data[2]) {
          if (e.playing && (m.data[1] == 24 || m.data[1] == 25)) {
            variation = true;
            selectBank(m.data[1] - 21);
            e.start();
          } else if (m.data[1] < 128) {
            // Preserve repeated strikes of the same key across UI updates.
            noteEvent = ((noteEvent + 128) & 0xff80) | m.data[1];
            for (int voice = 0; voice < 14; voice++)
              if (mapping[voice] == m.data[1]) {
                e.hit(voice, m.data[2] / 127.f);
                break;
              }
          }
        }
      }
      if (output) {
        if (untilPulse <= 0) {
          realtime(f, 0xf8);
          untilPulse += e.sr * 60.0 / (24 * e.bpm);
        }
        untilPulse--;
      }
      if (!e.external && e.playing && e.step == 31 && e.remaining <= 0)
        nextPattern();
      e.sample(out[0][f], out[1][f]);
    }
    e.playing = armed;
    e.bpm = manualTempo;
  }
};
Plugin *createPlugin() { return new FYL; }
END_NAMESPACE_DISTRHO

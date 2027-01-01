#include "../../instrument.hpp"
#include "mpc_plugin.h"
struct Fyl : mpc::Plugin {
  Instrument kit;
  std::atomic<unsigned> taps{0};
  std::atomic<unsigned> dirty{0xffff};
  void parameterChanged(int i, float v) override {
    if (i >= 65 && i < 79 && v > .5f)
      taps.fetch_or(1u << (i - 65));
    if (i >= 79)
      dirty.fetch_or(1u << (((i - 79) / 32) % 16));
  }
  static mpc::PluginInfo info() {
    mpc::PluginInfo i;
    i.name = "FYL CR-8000";
    i.vendor = "dzwerg";
    i.uniqueId = MPC_FOURCC('F', 'y', 'l', '8');
    i.version = 300;
    i.isInstrument = true;
    i.numInputs = 0;
    i.numOutputs = 2;
    return i;
  }
  Fyl() : mpc::Plugin(info()) {
    using namespace mpc;
#include "params.inc"
    for (int i = 0; i < 14; i++) {
      std::string id = "pad" + std::to_string(i + 1);
      auto pad = boolParam(id.c_str(), id.c_str(), false);
      pad.automatable = false;
      addParam(pad);
    }
    for (int bank = 0; bank < 5; bank++)
      for (int row = 0; row < 16; row++)
        for (int j = 0; j < 32; j++) {
          std::string id =
              "r" + std::to_string(row + 1) + "s" + std::to_string(j + 1);
          if (bank)
            id = "b" + std::to_string(bank + 1) + id;
          addParam(boolParam(id.c_str(), id.c_str(),
                             (factoryRow(bank, row) >> j) & 1));
        }
  }
  void prepare(double sr, int) override {
    kit.e.sr = sr;
    kit.silence();
    if (kit.e.playing)
      kit.e.start();
  }
  void process(mpc::ProcessContext &ctx) override {
    const int previous = kit.bank;
    for (int i = 0; i < 65; i++)
      kit.set(i, get(i));
    unsigned rows = dirty.exchange(0);
    if (previous != kit.bank)
      rows = 0xffff;
    if (rows) {
      for (int row = 0; row < 16; row++) {
        if (!(rows & (1u << row)))
          continue;
        unsigned bits = 0;
        for (int step = 0; step < 32; step++)
          if (getNormalised(79 + 512 * kit.bank + 32 * row + step) > .5f)
            bits |= 1u << step;
        kit.e.pattern[row] = bits;
      }
    }
    const unsigned pending = taps.exchange(0);
    for (int i = 0; i < 14; i++)
      if (pending & (1u << i))
        kit.e.hit(i, 1);
    int j = 0;
    for (int f = 0; f < ctx.numFrames; f++) {
      while (j < ctx.numMidiEvents && ctx.midi[j].sampleOffset <= f) {
        const auto &m = ctx.midi[j++];
        if (m.isNoteOn())
          kit.note(m.note(), m.velocity());
        if (m.isController() && m.controller() == 120)
          kit.silence();
      }
      kit.e.sample(ctx.outputs[0][f], ctx.outputs[1][f]);
    }
  }
};
MPC_PLUGIN_ENTRY(Fyl)

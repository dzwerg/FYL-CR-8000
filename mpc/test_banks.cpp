#include "src/Fyl.cpp"
#include <cassert>

static void check(Fyl &plugin, bool edited) {
  mpc::ProcessContext ctx{};
  for (int bank : {4, 1, 0, 3, 2}) {
    plugin.set(58, bank + 1);
    plugin.process(ctx);
    for (int row = 0; row < 16; ++row) {
      unsigned mask = factoryRow(bank, row);
      if (edited)
        mask ^= 1u << ((bank * 7 + row) % 32);
      assert(plugin.kit.e.pattern[row] == mask);
    }
  }
}

int main() {
  Fyl original, restored;
  assert(original.numParams() == 79 + 5 * 512);
  check(original, false);
  mpc::ProcessContext ctx{};
  const int lastFlam = 79 + 2 * 512 + 511;
  unsigned before = original.kit.e.pattern[15];
  original.set(lastFlam, 1 - original.get(lastFlam));
  original.process(ctx);
  assert(original.kit.e.pattern[15] == (before ^ (1u << 31)));
  original.set(lastFlam, 1 - original.get(lastFlam));
  for (int bank = 0; bank < 5; ++bank) {
    for (int row = 0; row < 16; ++row) {
      int step = (bank * 7 + row) % 32;
      int id = 79 + bank * 512 + row * 32 + step;
      original.set(id, 1 - original.get(id));
    }
  }
  check(original, true);
  const auto &state = original.internalSaveState();
  assert(restored.internalLoadState(state.data(), state.size()));
  check(restored, true);
}

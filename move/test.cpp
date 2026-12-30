#define _Static_assert static_assert
#include "plugin_api_v1.h"
#include <cassert>
#include <cstring>
#include <dlfcn.h>
int main() {
  auto lib = dlopen("build/move.so", RTLD_NOW);
  assert(lib);
  auto init = (move_plugin_init_v2_fn)dlsym(lib, MOVE_PLUGIN_INIT_V2_SYMBOL);
  assert(init);
  host_api_v1_t host{};
  host.api_version = 1;
  host.sample_rate = 44100;
  auto a = init(&host);
  assert(a && a->api_version == 2);
  auto p = a->create_instance("", "{}"), q = a->create_instance("", "{}");
  assert(p && q && p != q);
  auto sound = [&](void *inst) {
    int16_t out[256] = {};
    a->render_block(inst, out, 128);
    for (auto x : out)
      if (x)
        return true;
    return false;
  };
  uint8_t m[] = {144, 36, 110};
  a->on_midi(p, m, 3, 0);
  assert(sound(p) && !sound(q));
  char b[1024];
  char layout[16384];
  assert(a->get_param(p, "ui_hierarchy", layout, sizeof layout) > 0 &&
         strstr(layout, "drum13"));
  assert(a->get_param(p, "chain_params", layout, sizeof layout) > 0 &&
         strstr(layout, "v13_decay"));
  assert(a->get_param(p, "cur_voice", b, sizeof b) > 0 &&
         !strcmp(b, "1:drum0"));
  a->set_param(p, "v0_pan", "-0.7");
  a->set_param(p, "play", "1");
  assert(a->get_param(p, "state", b, 10) == -1);
  assert(a->get_param(p, "state", b, sizeof b) > 0);
  a->set_param(q, "state", b);
  assert(sound(q));
  assert(a->get_param(q, "v0_pan", b, sizeof b) > 0 && !strcmp(b, "-0.700"));
  a->set_param(q, "state", "{\"v1\":[0,0]}");
  assert(a->get_param(q, "v0_pan", b, sizeof b) > 0 && !strcmp(b, "-0.700"));
  a->destroy_instance(p);
  a->destroy_instance(q);
  // Verify every drum note in a clean slot, including clap suppression.
  constexpr uint8_t notes[] = {36, 38, 45, 50, 64, 63, 62,
                               56, 75, 37, 49, 42, 46, 39};
  for (auto n : notes) {
    auto voice = a->create_instance("", nullptr);
    assert(voice && !sound(voice));
    m[1] = n;
    if (n == 39) {
      a->set_param(voice, "modern", "0");
      a->on_midi(voice, m, 3, 0);
      assert(!sound(voice));
      a->set_param(voice, "modern", "1");
    }
    a->on_midi(voice, m, 3, 0);
    assert(sound(voice));
    a->destroy_instance(voice);
  }
  void *slots[16];
  for (auto &slot : slots) {
    slot = a->create_instance("", nullptr);
    assert(slot);
  }
  assert(!a->create_instance("", nullptr));
  for (auto slot : slots)
    a->destroy_instance(slot);
  dlclose(lib);
}

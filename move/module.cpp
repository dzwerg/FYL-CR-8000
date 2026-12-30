#define _Static_assert static_assert
#include "plugin_api_v1.h"
#undef _Static_assert
#include "../instrument.hpp"
#include <string.h>
#include "controls.inc"
struct Spec {
  const char *key;
  float lo, hi, initial;
};
static constexpr Spec specs[] = {
#include "params.inc"
};
constexpr int N = sizeof(specs) / sizeof(Spec);
static_assert(N == 65, "parameter count");
struct Slot {
  Instrument kit;
  float values[N];
  unsigned hits;
  int focus;
  bool used;
  void apply(int i, float v) {
    auto &s = specs[i];
    v = v < s.lo ? s.lo : v > s.hi ? s.hi : v;
    if (i >= 56 && i <= 58)
      v = int(v + .5f);
    kit.set(i, values[i] = v);
  }
};
static Slot slots[16];
static int rate = 44100;
static void *create(const char *, const char *) {
  for (auto &s : slots)
    if (!s.used) {
      s = Slot{};
      s.used = true;
      s.kit.e.sr = rate;
      for (int i = 0; i < N; i++)
        s.apply(i, specs[i].initial);
      return &s;
    }
  return nullptr;
}
static void destroy(void *p) {
  if (p)
    static_cast<Slot *>(p)->used = false;
}
static void midi(void *p, const uint8_t *m, int len, int) {
  if (!p || !m || len < 3)
    return;
  auto &s = *static_cast<Slot *>(p);
  if ((m[0] & 240) == 176 && m[1] == 120)
    s.kit.silence();
  if ((m[0] & 240) != 144 || !m[2])
    return;
  constexpr int notes[] = {36, 38, 45, 50, 64, 63, 62,
                           56, 75, 37, 49, 42, 46, 39};
  for (int i = 0; i < 14; i++)
    if (m[1] == notes[i]) {
      s.kit.note(m[1], m[2]);
      s.focus = i;
      s.hits++;
      break;
    }
}
static int indexOf(const char *k) {
  for (int i = 0; i < N; i++)
    if (!strncmp(k, specs[i].key, 32))
      return i;
  return -1;
}
// Bounded, locale-independent conversion on the audio thread.
static bool number(const char *&v, float &x) {
  bool neg = *v == '-';
  if (neg)
    v++;
  x = 0;
  int digits = 0;
  while (*v >= '0' && *v <= '9' && digits < 7) {
    x = x * 10 + (*v++ - '0');
    digits++;
  }
  if (!digits)
    return false;
  if (*v == '.') {
    ++v;
    float scale = .1f;
    for (int d = 0; d < 9 && *v >= '0' && *v <= '9'; d++) {
      x += scale * (*v++ - '0');
      scale *= .1f;
    }
  }
  if (neg)
    x = -x;
  return true;
}
static void set(void *p, const char *k, const char *v) {
  if (!p || !k || !v)
    return;
  auto &s = *static_cast<Slot *>(p);
  if (!strcmp(k, "state")) {
    if (strncmp(v, "{\"v1\":[", 7))
      return;
    v += 7;
    float temp[N];
    for (int i = 0; i < N; i++) {
      if (!number(v, temp[i]) || *v++ != (i == N - 1 ? ']' : ','))
        return;
    }
    if (*v != '}')
      return;
    for (int i = 0; i < N; i++)
      s.apply(i, temp[i]);
  } else {
    int i = indexOf(k);
    float x;
    if (i >= 0 && number(v, x) && !*v)
      s.apply(i, x);
  }
}
struct Writer {
  char *b;
  int cap, n = 0;
  void add(char c) {
    if (n < cap - 1)
      b[n] = c;
    n++;
  }
  void text(const char *s) {
    while (*s)
      add(*s++);
  }
  void integer(unsigned x) {
    if (x >= 10)
      integer(x / 10);
    add('0' + x % 10);
  }
  void value(float x) {
    if (x < 0) {
      add('-');
      x = -x;
    }
    unsigned v = unsigned(x * 1000 + .5f);
    integer(v / 1000);
    if (v % 1000) {
      add('.');
      for (int d = 100; d; d /= 10)
        add('0' + v / d % 10);
    }
  }
  int finish() {
    if (n >= cap) {
      b[0] = 0;
      return -1;
    }
    b[n] = 0;
    return n;
  }
};
static int get(void *p, const char *k, char *b, int cap) {
  if (!p || !k || !b || cap < 1)
    return -1;
  auto &s = *static_cast<Slot *>(p);
  Writer w{b, cap};
  if(!strcmp(k,"ui_hierarchy")){w.text(ui_hierarchy);return w.finish();}
  if(!strcmp(k,"chain_params")){w.text(chain_params);return w.finish();}
  if (!strcmp(k, "state")) {
    w.text("{\"v1\":[");
    for (int i = 0; i < N; i++) {
      if (i)
        w.add(',');
      w.value(s.values[i]);
    }
    w.text("]}");
  } else if (!strcmp(k, "cur_voice")) {
    if (s.hits) {
      w.integer(s.hits);
      w.text(":drum");
      w.integer(s.focus);
    }
  } else if (strcmp(k, "preset_name")) {
    int i = indexOf(k);
    if (i < 0)
      return -1;
    w.value(s.values[i]);
  }
  return w.finish();
}
static void render(void *p, int16_t *out, int frames) {
  if (!p || !out)
    return;
  auto &s = *static_cast<Slot *>(p);
  for (int i = 0; i < frames; i++) {
    float l, r;
    s.kit.e.sample(l, r);
    *out++ = int16_t(l * 32767);
    *out++ = int16_t(r * 32767);
  }
}
extern "C" __attribute__((visibility("default"))) plugin_api_v2_t *
move_plugin_init_v2(const host_api_v1_t *h) {
  static plugin_api_v2_t api = {2,   create, destroy, midi,
                                set, get,    nullptr, render};
  if (h && h->sample_rate > 0)
    rate = h->sample_rate;
  return &api;
}

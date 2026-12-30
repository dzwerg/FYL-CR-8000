#pragma once
struct Engine {
  static constexpr int N = 14;
  struct Channel {
    float filter = 0, gain = .7f, pan = 0, tune = 1, length = 1, env = 0, a = 0,
          b = 0, velocity = 0;
    int age = 0, repeat = 0;
  };
  Channel v[N];
  float sr = 48000, bpm = 120, swing = 0, tolerance = 0, wear = 0, hum = 0,
        sag = 0;
  bool modern = true, playing = false, external = false;
  unsigned pattern[16] = {}, seed = 47;
  int step = -1, ticks = 0;
  double remaining = 0, clock = 0;
  float metal[6] = {}, noiseLow = 0, mains = 0, drift = 0;
  static float wave(float p) {
    float x = p * 2 - 1;
    return 4 * x * (1 - __builtin_fabsf(x));
  }
  static float osc(float &p, float d) {
    p += d;
    p -= int(p);
    return wave(p);
  }
  void hit(int i, float vel, bool flam = false) {
    if (i < 0 || i >= N || (i == 13 && !modern))
      return;
    if (i == 11 || i == 12)
      v[23 - i].env = 0;
    auto &c = v[i];
    c.age = 0;
    c.a = c.b = 0;
    c.env = c.velocity = vel;
    c.repeat = flam ? int(.026f * sr) : 0;
  }
  void start() {
    playing = true;
    step = -1;
    remaining = clock = ticks = 0;
  }
  void advance() {
    step = (step + 1) % 32;
    unsigned m = 1u << step;
    for (int i = 0; i < N; i++)
      if (pattern[i] & m)
        hit(i, pattern[14] & m ? 1 : .251f, pattern[15] & m);
  }
  void pulse() {
    if (playing && external) {
      if (ticks % 6 == 0)
        advance();
      ticks = (ticks + 1) % 192;
    }
  }
  void sample(float &l, float &r) {
    if (!(sr >= 8000 && sr <= 768000)) {
      l = r = 0;
      return;
    }
    constexpr float freq[] = {57, 227, 106, 152, 200, 294, 690, 555, 2330};
    constexpr float decay[] = {96, 72, 200, 150, 170, 100, 15,
                               36, 14, 30,  380, 74,  300, 90};
    constexpr float cp[] = {794, 647, 524, 444, 368, 283};
    if (playing && !external) {
      if (remaining <= 0) {
        advance();
        remaining += sr * 15.0 / bpm * (1 + (step % 2 ? -swing : swing));
      }
      remaining--;
    }
    float rail = 1 - .04f * wear + .018f * sag * osc(drift, 1.3f / sr);
    l = r = .008f * hum * osc(mains, 50 / sr);
    float bank = 0;
    for (int j = 0; j < 6; j++) {
      osc(metal[j], cp[j] * rail / sr);
      bank += metal[j] < .5f ? .25f : -.25f;
    }
    seed = 1664525u * seed + 1013904223u;
    float noise = (seed >> 8) / 8388608.f - 1;
    noiseLow += 8000 / sr * (noise - noiseLow);
    for (int i = 0; i < N; i++) {
      auto &c = v[i];
      if (c.repeat && !--c.repeat)
        hit(i, c.velocity);
      if (i == 13 && !modern) {
        c.env = 0;
        continue;
      }
      if (c.env < .00001f)
        continue;
      float t = c.age++ / sr;
      float pitch =
          c.tune * rail * (1 + tolerance * ((i * 17 % 13) - 6) * .008f) / sr;
      float x;
      if (i < 9) {
        x = osc(c.a, pitch * freq[i]);
        if (i == 0 || i == 1 || i == 7) {
          float y = osc(c.b, pitch * (i == 0 ? 88 : i == 1 ? 333 : 800));
          x += .65f * y / (1 + t * (i == 1 ? 500 : i == 0 ? 80 : 1));
          if (i == 1)
            x = .52f * x + .86f * (noise - noiseLow);
        }
      } else if (i == 13) {
        if (c.age == int(.011f * sr) || c.age == int(.022f * sr) ||
            c.age == int(.033f * sr))
          c.env = c.velocity;
        x = noise - noiseLow;
      } else {
        c.filter +=
            (9000 * c.tune < sr ? 9000 * c.tune / sr : 1.f) * (bank - c.filter);
        x = bank - c.filter + .26f * noise;
      }
      float ms = decay[i] * c.length * (1 + .25f * wear);
      if (i == 13 && t < .033f)
        ms = 12;
      float out = .32f * c.gain * x * c.env;
      c.env *= 1 - 4605.f / (ms * sr);
      l += out * (1 - c.pan);
      r += out * (1 + c.pan);
    }
    l = l / (1 + __builtin_fabsf(l));
    r = r / (1 + __builtin_fabsf(r));
  }
};

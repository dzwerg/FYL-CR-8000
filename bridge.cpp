#include "engine.hpp"
#include "patterns.hpp"
static Engine e;
static float data[8192];
extern "C" {
unsigned factory(unsigned bank, unsigned row) { return factoryRow(bank, row); }
void setup(float rate, int modern, float bpm, float swing, float tol,
           float wear, float hum, float sag) {
  e.sr = rate;
  e.modern = modern;
  e.bpm = bpm;
  e.swing = swing;
  e.tolerance = tol;
  e.wear = wear;
  e.hum = hum;
  e.sag = sag;
}
void channel(int i, unsigned bits, float gain, float pan, float tune,
             float length) {
  if (unsigned(i) >= 16)
    return;
  e.pattern[i] = bits;
  if (i < 14) {
    auto &v = e.v[i];
    v.gain = gain;
    v.pan = pan;
    v.tune = tune;
    v.length = length;
  }
}
void hit(int i, float a) { e.hit(i, a); }
void run(int state) {
  e.external = state == 2;
  if (state)
    e.start();
  else
    e.playing = false;
}
void tick() { e.pulse(); }
int position() { return e.step; }
float *render(int n) {
  for (int i = 0; i < n && i < 4096; i++)
    e.sample(data[2 * i], data[2 * i + 1]);
  return data;
}
}

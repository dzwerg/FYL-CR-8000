#include "engine.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <initializer_list>
int main() {
  for (int rate : {44100, 48000, 96000}) {
    float l, r;
    for (int i = 0; i < 14; i++) {
      Engine e;
      e.sr = rate;
      e.hit(i, 1);
      double head = 0, tail = 0, re = 0, im = 0;
      float peak = 0;
      int hz[] = {57,  227,  106, 152, 200, 294, 690,
                  555, 2330, 794, 524, 444, 444, 4000};
      for (int j = 0; j < rate; j++) {
        e.sample(l, r);
        assert(std::isfinite(l) && l == r && fabs(l) < 1);
        if (j < rate / 100) {
          head += l * l;
          peak = fmax(peak, fabs(l));
        }
        if (j > rate / 2)
          tail += l * l;
        double angle = 6.283185307 * hz[i] * j / rate;
        re += l * cos(angle);
        im += l * sin(angle);
      }
      assert(head > .001 && tail < head * .01 && peak > .01);
      double mag = hypot(re, im);
      if (i < 9)
        assert(mag > 2);
      if (rate == 48000)
        printf("%d %dHz magnitude %.2f peak %.3f\n", i, hz[i], mag, peak);
    }
    Engine e;
    e.sr = rate;
    e.modern = false;
    e.hit(13, 1);
    assert(!e.v[13].env);
    e.start();
    e.swing = .25;
    for (int j = 0; j < 4 * rate; j++)
      e.sample(l, r);
    assert(e.step == 31);
    e.sample(l, r);
    assert(e.step == 0);
    e.external = true;
    e.start();
    for (int j = 0; j < 192; j++) {
      e.pulse();
      assert(e.step == j / 6);
    }
  }
  Engine e;
  for (auto &p : e.pattern)
    p = ~0u;
  e.start();
  float l, r;
  double sum = 0;
  auto begin = clock();
  for (int j = 0; j < 480000; j++) {
    e.sample(l, r);
    sum += l * l;
  }
  printf("10s 48k CPU %.4fs energy %.2f\n",
         double(clock() - begin) / CLOCKS_PER_SEC, sum);
}

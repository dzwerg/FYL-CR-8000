#include "DPF/distrho/src/clap/entry.h"
#include "DPF/distrho/src/clap/ext/params.h"
#include "DPF/distrho/src/clap/plugin-factory.h"
#include <cassert>
#include <cmath>
#include <dlfcn.h>
#include <initializer_list>
int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "./bin/FYL-CR-8000.clap";
  auto lib = dlopen(path, RTLD_NOW);
  assert(lib);
  auto entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry");
  assert(entry && entry->init(path));
  auto f =
      (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
  auto noop = [](const clap_host_t *) {};
  clap_host_t host = {
      CLAP_VERSION,
      nullptr,
      "FYL Test",
      "dzwerg",
      "https://github.com/dzwerg",
      "1",
      [](const clap_host_t *, const char *) -> const void * { return nullptr; },
      noop,
      noop,
      noop};
  auto p = f->create_plugin(f, &host, f->get_plugin_descriptor(f, 0)->id);
  assert(p && p->init(p) && p->activate(p, 48000, 1, 128) &&
         p->start_processing(p));
  float a[128], b[128], *channels[] = {a, b};
  clap_audio_buffer_t out = {channels, nullptr, 2, 0, 0};
  clap_event_midi_t ev = {
      {sizeof(ev), 37, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_MIDI, 0},
      0,
      {144, 36, 100}};
  clap_input_events_t in = {
      &ev, [](const clap_input_events_t *) { return 1u; },
      [](const clap_input_events_t *l,
         uint32_t) -> const clap_event_header_t * {
        return &static_cast<clap_event_midi_t *>(l->ctx)->header;
      }};
  clap_output_events_t events = {
      nullptr, [](const clap_output_events_t *, const clap_event_header_t *) {
        return true;
      }};
  clap_process_t q = {};
  q.steady_time = -1;
  q.frames_count = 128;
  q.audio_outputs = &out;
  q.audio_outputs_count = 1;
  q.in_events = &in;
  q.out_events = &events;
  for (int n : {36, 38, 45, 50, 64, 63, 62, 56, 75, 37, 49, 42, 46, 39}) {
    ev.data[1] = n;
    assert(p->process(p, &q) != CLAP_PROCESS_ERROR);
    for (float x : a)
      assert(std::isfinite(x));
    assert(fabs(a[60]) + fabs(a[71]) > 0);
    in.size = [](const clap_input_events_t *) { return 0u; };
    for (int j = 0; j < 500; j++)
      p->process(p, &q);
    in.size = [](const clap_input_events_t *) { return 1u; };
  }
  // Exercise real CLAP parameter IDs, independent of plugin enumeration order.
  auto params = static_cast<const clap_plugin_params_t *>(
      p->get_extension(p, CLAP_EXT_PARAMS));
  assert(params && params->count(p) == 278);
  auto set = [&](unsigned index, double value) {
    clap_param_info_t info{};
    assert(params->get_info(p, index, &info));
    clap_event_param_value_t change{};
    change.header = {sizeof(change), 0, CLAP_CORE_EVENT_SPACE_ID,
                     CLAP_EVENT_PARAM_VALUE, 0};
    change.param_id = info.id;
    change.cookie = info.cookie;
    change.note_id = change.port_index = change.channel = change.key = -1;
    change.value = value;
    in.ctx = &change;
    params->flush(p, &in, &events);
    double actual = 0;
    assert(params->get_value(p, info.id, &actual) &&
           fabs(actual - value) < 1e-4);
  };
  auto render = [&](int blocks) {
    in.size = [](const clap_input_events_t *) { return 0u; };
    double energy = 0;
    for (int j = 0; j < blocks; j++) {
      assert(p->process(p, &q) != CLAP_PROCESS_ERROR);
      for (float x : a) {
        assert(std::isfinite(x));
        energy += x * x;
      }
    }
    in.size = [](const clap_input_events_t *) { return 1u; };
    return energy;
  };
  assert(render(2) == 0);
  set(65, 0);
  set(66, 32768);
  set(224, 65535);
  set(65, 0x1141);
  set(66, 0x1141);
  set(224, 0);
  set(59, 240);
  set(60, .25);
  set(61, .15);
  set(62, .1);
  set(63, 0);
  set(64, .3);
  for (int bank = 1; bank <= 5; bank++) {
    set(58, bank);
    set(57, 1);
    assert(render(1) > 0);
    assert(render(750) > 1);
    set(57, 0);
    render(500);
    assert(render(2) == 0);
  }
  auto current = [&] {
    clap_param_info_t info{};
    double value = 0;
    assert(params->get_info(p, 260, &info));
    assert(params->get_value(p, info.id, &value));
    return int(value);
  };
  // 32 sixteenths at 240 BPM = 96000 frames = 750 blocks.
  for (int i = 65; i < 97; i++)
    set(i, 0);
  set(227, 2);
  set(228, 1);
  set(229, 2);
  set(226, 1);
  set(57, 1);
  assert(render(750) == 0 && current() == 1);
  assert(render(1) > 0 && current() == 2);
  set(226, 1); // Repeated automation must not rewind the song.
  render(749);
  assert(current() == 2);
  render(1);
  assert(current() == 1);
  for (int n : {24, 25}) {
    ev.header.time = 0;
    ev.data[1] = n;
    in.ctx = &ev;
    assert(p->process(p, &q) != CLAP_PROCESS_ERROR);
    render(749);
    assert(current() == n - 20);
    render(1);
    assert(current() == 1);
  }
  set(226, 0);
  assert(current() == 5);
  set(57, 0);
  render(500);
  clap_event_transport_t transport{};
  q.transport = &transport;
  transport.flags = CLAP_TRANSPORT_HAS_TEMPO;
  transport.tempo = 120;
  set(261, 1);
  set(226, 1);
  set(57, 1);
  assert(render(1600) == 0);
  transport.flags |= CLAP_TRANSPORT_IS_PLAYING;
  assert(render(1500) == 0 && current() == 1);
  assert(render(1) > 0 && current() == 2);
  transport.flags |=
      CLAP_TRANSPORT_HAS_BEATS_TIMELINE | CLAP_TRANSPORT_HAS_TIME_SIGNATURE;
  transport.tsig_num = transport.tsig_denom = 4;
  transport.song_pos_beats = 16 * CLAP_BEATTIME_FACTOR;
  render(1);
  assert(current() == 1);
  transport.song_pos_beats = 8 * CLAP_BEATTIME_FACTOR;
  render(1);
  assert(current() == 2);
  transport.flags &= ~CLAP_TRANSPORT_IS_PLAYING;
  render(600);
  assert(render(5) == 0);
  set(57, 0);
  set(261, 0);
  set(262, 81);
  auto strike = [&](int n, int velocity) {
    ev.data[1] = n;
    ev.data[2] = velocity;
    in.ctx = &ev;
    assert(p->process(p, &q) != CLAP_PROCESS_ERROR);
    clap_param_info_t info{};
    double value = 0;
    assert(params->get_info(p, 276, &info) &&
           params->get_value(p, info.id, &value));
    return int(value);
  };
  int old = strike(36, 100);
  assert(render(2) == 0);
  assert(strike(81, 0) == old && render(2) == 0);
  int learned = strike(81, 100);
  assert((learned & 127) == 81 && render(2) > 0);
  assert(strike(81, 100) != learned);
  set(262, 36);
  q.transport = nullptr;
  set(277, 1);
  set(57, 1);
  auto message = [&](int status) {
    ev.data[0] = status;
    ev.header.time = 37;
    in.ctx = &ev;
    assert(p->process(p, &q) != CLAP_PROCESS_ERROR);
  };
  render(800);
  assert(current() == 1);
  message(0xfa);
  for (int k = 0; k < 192; k++)
    message(0xf8);
  assert(current() == 1);
  message(0xfc);
  message(0xf8);
  assert(current() == 1);
  message(0xfb);
  message(0xf8);
  assert(current() == 2);
  for (int i = 0; i < 37; i++)
    assert(a[i] == 0);
  assert(render(2) > 0);
  message(0xfa);
  assert(current() == 1);
  set(57, 0);
  struct Trace {
    unsigned frame = 0, ticks = 0, starts = 0, stops = 0;
  } trace;
  events.ctx = &trace;
  events.try_push = [](const clap_output_events_t *out,
                       const clap_event_header_t *h) {
    if (h->type != CLAP_EVENT_MIDI)
      return true;
    auto &t = *static_cast<Trace *>(out->ctx);
    auto status = reinterpret_cast<const clap_event_midi_t *>(h)->data[0];
    if (status == 0xfa) {
      assert(t.frame + h->time == 0);
      t.starts++;
    } else if (status == 0xfc) {
      assert(t.frame + h->time == 48000);
      t.stops++;
    } else {
      assert(status == 0xf8 && t.frame + h->time == 1000 * t.ticks);
      t.ticks++;
    }
    return true;
  };
  set(59, 120);
  set(277, 2);
  set(57, 1);
  for (; trace.frame < 48000; trace.frame += 128)
    render(1);
  set(57, 0);
  render(2);
  assert(trace.starts == 1 && trace.ticks == 48 && trace.stops == 1);
  p->stop_processing(p);
  p->deactivate(p);
  p->destroy(p);
  entry->deinit();
  dlclose(lib);
}

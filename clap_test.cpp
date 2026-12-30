#include "DPF/distrho/src/clap/entry.h"
#include "DPF/distrho/src/clap/plugin-factory.h"
#include <cassert>
#include <cmath>
#include <dlfcn.h>
#include <initializer_list>
int main() {
  const char *path = "./bin/FYL-CR-8000.clap";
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
  p->stop_processing(p);
  p->deactivate(p);
  p->destroy(p);
  entry->deinit();
  dlclose(lib);
}

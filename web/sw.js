const key = "fyl-cr-v2";
self.oninstall = (e) =>
  e.waitUntil(
    caches
      .open(key)
      .then((c) =>
        c.addAll([
          "./",
          "index.html",
          "app.mjs",
          "config.mjs",
          "midi.mjs",
          "worklet.mjs",
          "style.css",
          "core.wasm",
          "wav.mjs",
          "archive.mjs",
        ]),
      ),
  );
self.onfetch = (e) =>
  e.respondWith(
    caches
      .open(key)
      .then(async (c) => (await c.match(e.request)) || fetch(e.request)),
  );

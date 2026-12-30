import { apply, names } from "./config.mjs";
import { encode, decode } from "./midi.mjs";
import { wav } from "./wav.mjs";
import { zip } from "./archive.mjs";
const $ = (id) => document.getElementById(id);
const module = await WebAssembly.compileStreaming(fetch("core.wasm"));
const { factory } = new WebAssembly.Instance(module).exports;
const titles = ["Kupfer", "Nachtbus", "Kieswerk", "Intro", "Fill-in"];
let s = {
  modern: true,
  global: [116, 0.08, 0, 0, 0, 0],
  channels: Array.from({ length: 14 }, () => [0.72, 0, 1, 1]),
  notes: [36, 38, 45, 50, 64, 63, 62, 56, 75, 37, 49, 42, 46, 39],
  bank: 0,
  banks: titles.map((_, bank) =>
    Array.from({ length: 16 }, (_, row) => factory(bank, row) >>> 0),
  ),
};
let ctx,
  node,
  running = false,
  selected = 0,
  history = [],
  parts = [],
  record = false,
  midi,
  learning = false,
  mode = 0,
  song = false,
  bar = 0,
  back = null;
const post = (d) => node?.port.postMessage(d);
const send = (x) => midi?.outputs.forEach((o) => o.send([x]));
const update = () => post({ state: { ...s, out: mode === 2 } });
const pcm = (a) => Int16Array.from(a, (x) => Math.round(x * 32767));
let audioReady;
async function audio() {
  // REC, Start and pad presses can arrive during the same Worklet load.
  if (!audioReady) audioReady = openAudio();
  await audioReady;
  await ctx.resume();
}
async function openAudio() {
  try {
    ctx = new AudioContext({ latencyHint: "interactive" });
    await ctx.audioWorklet.addModule("worklet.mjs");
    node = new AudioWorkletNode(ctx, "drum", {
      processorOptions: module,
      outputChannelCount: [2],
    });
    node.onprocessorerror = () => {
      $("msg").textContent = "AudioWorklet angehalten";
    };
    node.connect(ctx.destination);
    node.port.onmessage = ({ data: d }) => {
      if (d.audio) parts.push(pcm(d.audio));
      if (d.tick) send(248);
      if (d.step !== undefined) {
        steps.forEach((b, j) => b.classList.toggle("now", j === d.step));
        if (d.step === 31) {
          if (back !== null) {
            s.bank = back;
            back = null;
            draw();
          } else if (song) {
            s.bank = list()[++bar % list().length];
            draw();
          }
        }
      }
    };
    update();
  } catch (error) {
    audioReady = undefined;
    node = undefined;
    if (ctx) await ctx.close();
    throw error;
  }
}
function list() {
  let a = $("order")
    .value.split(/\s+/)
    .map((x) => Number(x) - 1)
    .filter((x) => Number.isInteger(x) && x >= 0 && x < 5);
  return a.length ? a : [0];
}
async function start(on) {
  await audio();
  running = on;
  if (on && song && back === null) {
    bar = 0;
    s.bank = list()[0];
  }
  draw();
  post({ run: on ? (mode === 1 ? 2 : 1) : 0 });
  if (mode === 2) send(on ? 250 : 252);
  $("play").textContent = on ? "■ Stop" : "▶ Start";
  $("play").classList.toggle("on", on);
}
$("play").onclick = () => start(!running);
function buttons(id, labels, fn) {
  return labels.map((x, i) => {
    let b = document.createElement("button");
    b.textContent = x;
    b.onclick = () => fn(i);
    $(id).append(b);
    return b;
  });
}
const pads = buttons("pads", names, async (i) => {
  selected = i;
  draw();
  if (i < 14) {
    await audio();
    post({ hit: [i, 1] });
  }
});
const steps = buttons(
  "steps",
  Array.from({ length: 32 }, (_, i) => i + 1),
  (i) => {
    remember();
    s.banks[s.bank][selected] ^= 1 << i;
    draw();
  },
);
titles.forEach((x, i) => $("bank").add(new Option(i + 1 + " · " + x)));
function ranges(id, labels, values, offset = 0) {
  $(id).replaceChildren();
  labels.forEach(([name, min, max], i) => {
    let l = document.createElement("label"),
      b = document.createElement("input"),
      t = document.createElement("span");
    b.type = "range";
    b.min = min;
    b.max = max;
    b.step = 0.01;
    b.value = values[i + offset];
    b.setAttribute("aria-label", name);
    b.oninput = () => {
      values[i + offset] = +b.value;
      t.textContent = name + " " + Number(b.value).toFixed(2);
      update();
    };
    t.textContent = name + " " + Number(b.value).toFixed(2);
    l.append(t, b);
    $(id).append(l);
  });
}
function draw() {
  $("model").selectedIndex = +!s.modern;
  $("tempo").value = s.global[0];
  $("bank").selectedIndex = s.bank;
  pads[13].disabled = !s.modern;
  pads.forEach((b, i) => b.classList.toggle("on", i === selected));
  steps.forEach((b, i) =>
    b.classList.toggle("on", !!((s.banks[s.bank][selected] >> i) & 1)),
  );
  ranges(
    "global",
    [
      ["Swing", 0, 0.4],
      ["Toleranz", 0, 1],
      ["Alter", 0, 1],
      ["Brumm", 0, 1],
      ["Spannung", 0, 1],
    ],
    s.global,
    1,
  );
  if (selected < 14)
    ranges(
      "voice",
      [
        ["Level", 0, 1],
        ["Pan", -1, 1],
        ["Tone", 0.5, 2],
        ["Decay", 0.3, 3],
      ],
      s.channels[selected],
    );
  else
    $("voice").textContent =
      names[selected] + " · gilt für alle Stimmen des Schritts";
  update();
}
function remember() {
  history.push(structuredClone(s));
  if (history.length > 30) history.shift();
}
$("model").onchange = (e) => {
  s.modern = !e.target.selectedIndex;
  if (!s.modern && selected === 13) selected = 0;
  draw();
};
$("tempo").onchange = (e) => {
  s.global[0] = Math.max(33, Math.min(375, +e.target.value));
  draw();
};
$("bank").onchange = (e) => {
  s.bank = e.target.selectedIndex;
  back = null;
  draw();
};
$("song").onclick = () => {
  $("song").classList.toggle("on", (song = !song));
};
for (let [id, i] of [
  ["intro", 3],
  ["fill", 4],
])
  $(id).onclick = () => {
    back = back ?? s.bank;
    s.bank = i;
    draw();
    start(true);
  };
$("undo").onclick = () => {
  s = history.pop() ?? s;
  draw();
};
$("sound").onclick = () => {
  remember();
  s.channels = s.channels.map(() => [
    0.5 + Math.random() * 0.5,
    Math.random() - 0.5,
    0.7 + Math.random() * 0.6,
    0.6 + Math.random(),
  ]);
  draw();
};
$("dice").onclick = () => {
  remember();
  s.banks[s.bank] = names.map((_, i) =>
    Array.from({ length: 32 }).reduce(
      (a, _, j) =>
        a |
        (Math.random() < (i === 11 ? 0.45 : i === 0 || i === 14 ? 0.25 : 0.07)
          ? 1 << j
          : 0),
      0,
    ),
  );
  draw();
};
function save(name, data) {
  let a = document.createElement("a");
  a.href = URL.createObjectURL(data);
  a.download = "FYL-" + name;
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 30000);
}
$("save").onclick = () =>
  save(
    "preset.json",
    new Blob([JSON.stringify({ ...s, order: $("order").value })]),
  );
$("mid").onclick = () => save("pattern.mid", new Blob([encode(s)]));
$("load").onchange = async (e) => {
  try {
    let f = e.target.files[0];
    if (f.size > 2e6) throw Error();
    if (/\.mid(i)?$/i.test(f.name)) {
      let a = decode(await f.arrayBuffer(), s.notes);
      remember();
      s.banks[s.bank] = a;
    } else {
      let x = JSON.parse(await f.text());
      const arr = (a, n, test) =>
        Array.isArray(a) && a.length === n && a.every(test);
      const valid = (a, r) =>
        arr(
          a,
          r.length,
          (v, i) => Number.isFinite(v) && v >= r[i][0] && v <= r[i][1],
        );
      if (!(
        typeof x.modern === "boolean" &&
        Number.isInteger(x.bank) &&
        x.bank >= 0 &&
        x.bank < 5 &&
        arr(x.banks, 5, (p) =>
          arr(
            p,
            16,
            (v) => Number.isInteger(v) && v >= -2147483648 && v <= 4294967295,
          ),
        ) &&
        valid(x.global, [
          [33, 375],
          [0, 0.4],
          [0, 1],
          [0, 1],
          [0, 1],
          [0, 1],
        ]) &&
        arr(x.channels, 14, (c) =>
          valid(c, [
            [0, 1],
            [-1, 1],
            [0.5, 2],
            [0.3, 3],
          ]),
        ) &&
        arr(x.notes, 14, (v) => Number.isInteger(v) && v >= 0 && v < 128)
      ))
        throw Error();
      remember();
      s = x;
      $("order").value = x.order ?? "1";
    }
    draw();
    $("msg").textContent = "Import OK";
  } catch {
    $("msg").textContent = "Ungültige Datei";
  } finally {
    e.target.value = "";
  }
};
async function connect() {
  await audio();
  midi ??= await navigator.requestMIDIAccess();
  midi.inputs.forEach(
    (input) =>
      (input.onmidimessage = ({ data: [a, n, v] }) => {
        if (mode === 1) {
          if (a === 250) start(true);
          if (a === 252) start(false);
          if (a === 248) post({ tick: true });
        }
        if (a >> 4 === 9 && v) {
          if (learning && selected < 14) {
            let old = s.notes.indexOf(n);
            if (old >= 0) s.notes[old] = s.notes[selected];
            s.notes[selected] = n;
            learning = false;
            $("learn").classList.remove("on");
          }
          let i = s.notes.indexOf(n);
          if (i >= 0) post({ hit: [i, v / 127] });
        }
      }),
  );
  $("msg").textContent =
    midi.inputs.size + " MIDI In · " + midi.outputs.size + " Out";
}
$("learn").onclick = async () => {
  await connect();
  $("learn").classList.toggle("on", (learning = !learning));
};
$("sync").onclick = async () => {
  await connect();
  if (running) await start(false);
  mode = (mode + 1) % 3;
  $("sync").textContent = ["Clock off", "Clock In", "Clock Out"][mode];
};
$("rec").onclick = async () => {
  await audio();
  record = !record;
  $("rec").classList.toggle("on", record);
  if (record) parts = [];
  post({ record });
  if (!record) save("live.wav", wav(parts, ctx.sampleRate));
};
function bounce(i, kit) {
  let e = new WebAssembly.Instance(module).exports,
    state = structuredClone(s);
  if (i >= 0) {
    state.global[4] = 0;
    state.channels.forEach((c, j) => {
      if (i !== j) c[0] = 0;
    });
  }
  apply(e, state, 48000);
  if (kit) e.hit(i, 1);
  else e.run(1);
  let n = kit ? 96000 : Math.round((48000 * 480) / s.global[0]);
  let buf = new Float32Array(e.memory.buffer, e.render(0), 8192),
    out = new Int16Array(n * 2);
  for (let j = 0; j < n; j += 4096) {
    let count = Math.min(4096, n - j);
    e.render(count);
    out.set(pcm(buf.subarray(0, count * 2)), 2 * j);
  }
  return wav([out], 48000);
}
$("loop").onclick = () => save("loop.wav", bounce(-1, false));
for (let id of ["kit", "stems"])
  $(id).onclick = async () => {
    let files = names
      .slice(0, s.modern ? 14 : 13)
      .map((x, i) => [x + ".wav", bounce(i, id === "kit")]);
    save(id + ".zip", await zip(files));
  };
window.onunhandledrejection = (e) => ($("msg").textContent = e.reason.message);
draw();
if ("serviceWorker" in navigator) navigator.serviceWorker.register("./sw.js");

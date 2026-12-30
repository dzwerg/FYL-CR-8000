import { apply } from "./config.mjs";
class Drum extends AudioWorkletProcessor {
  constructor({ processorOptions: m }) {
    super();
    const e = (this.e = new WebAssembly.Instance(m).exports);
    this.buf = new Float32Array(e.memory.buffer, e.render(0), 8192);
    this.pos = -1;
    this.clock = 0;
    this.port.onmessage = ({ data: d }) => {
      if (d.state) {
        this.s = d.state;
        apply(e, this.s, sampleRate);
      }
      if (d.hit) e.hit(...d.hit);
      if (d.run !== undefined) {
        e.run(d.run);
        this.active = d.run;
        this.pos = -1;
        this.clock = 0;
      }
      if (d.tick) e.tick();
      if (d.record !== undefined) this.rec = d.record;
    };
  }
  process(_, [[l, r]]) {
    let e = this.e,
      n = l.length;
    e.render(n);
    for (let j = 0; j < n; j++) {
      l[j] = this.buf[j * 2];
      r[j] = this.buf[j * 2 + 1];
    }
    if (this.rec) this.port.postMessage({ audio: this.buf.slice(0, n * 2) });
    if (this.active === 1 && this.s.out) {
      this.clock -= n;
      if (this.clock <= 0) {
        this.port.postMessage({ tick: true });
        this.clock += (sampleRate * 2.5) / this.s.global[0];
      }
    }
    if (this.active && this.pos !== e.position()) {
      this.pos = e.position();
      this.port.postMessage({ step: this.pos });
    }
    return true;
  }
}
registerProcessor("drum", Drum);

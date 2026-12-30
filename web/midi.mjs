export function encode(s) {
  let a = [],
    prev = 0;
  const put = (t, ...msg) => {
    let d = t - prev;
    prev = t;
    if (d >= 128) a.push(128 | (d >> 7));
    a.push(d & 127, ...msg);
  };
  let us = Math.round(6e7 / s.global[0]);
  put(0, 255, 81, 3, us >> 16, us >> 8, us);
  let p = s.banks[s.bank];
  for (let j = 0; j < 32; j++) {
    let t = j * 24 + (j % 2 ? Math.round(s.global[1] * 24) : 0);
    for (let k = 0; k < ((p[15] >> j) & 1 ? 2 : 1); k++)
      for (let off = 0; off < 2; off++)
        for (let i = 0; i < (s.modern ? 14 : 13); i++)
          if ((p[i] >> j) & 1)
            put(
              t + k * 5 + off * 2,
              153,
              s.notes[i],
              off ? 0 : (p[14] >> j) & 1 ? 127 : 64,
            );
  }
  put(768, 255, 47, 0);
  return new Uint8Array([
    77,
    84,
    104,
    100,
    0,
    0,
    0,
    6,
    0,
    0,
    0,
    1,
    0,
    96,
    77,
    84,
    114,
    107,
    0,
    0,
    a.length >> 8,
    a.length,
    ...a,
  ]);
}
export function decode(b, notes) {
  let v = new DataView(b),
    p = 14,
    out = Array(16).fill(0),
    ppq = v.getUint16(12);
  const check = (x) => {
    if (!x) throw Error("MIDI-Format");
  };
  check(
    v.getUint32(0) == 0x4d546864 &&
      v.getUint32(4) == 6 &&
      v.getUint16(8) < 2 &&
      ppq > 0 &&
      ppq < 32768,
  );
  for (let j = 0; j < v.getUint16(10); j++) {
    check(v.getUint32(p) == 0x4d54726b);
    let end = p + 8 + v.getUint32(p + 4);
    p += 8;
    check(end <= b.byteLength);
    let t = 0,
      status = 0;
    const read = () => {
      check(p < end);
      return v.getUint8(p++);
    };
    const vl = () => {
      let x = 0,
        c;
      do {
        c = read();
        x = x * 128 + (c & 127);
        check(x < 2 ** 28);
      } while (c & 128);
      return x;
    };
    while (p < end) {
      t += vl();
      if (v.getUint8(p) & 128) status = read();
      check(status >= 128);
      if (status >= 240) {
        if (status === 255) read();
        let len = vl();
        p += len;
        check(p <= end);
        status = 0;
        continue;
      }
      let i = notes.indexOf(read()),
        vel = [12, 13].includes(status >> 4) ? 0 : read(),
        step = Math.floor((t * 4) / ppq + 0.125);
      if (status >> 4 === 9 && vel && i >= 0 && step < 32) {
        let m = 1 << step;
        if (out[i] & m) out[15] |= m;
        out[i] |= m;
        if (vel >= 100) out[14] |= m;
      }
    }
  }
  return out;
}

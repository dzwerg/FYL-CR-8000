export const names =
  "Bass Snare Tom-L Tom-H Conga-L Conga-M Conga-H Bell Claves Rim Cymbal Closed Open Clap Accent Flam".split(
    " ",
  );
export function apply(e, s, rate) {
  e.setup(rate, +s.modern, ...s.global);
  s.banks[s.bank].forEach((bits, i) =>
    e.channel(i, bits, ...(s.channels[i] || [0, 0, 1, 1])),
  );
}

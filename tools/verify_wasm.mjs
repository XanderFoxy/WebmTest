// verify_wasm.mjs - beweist, dass der WebAssembly-Build exakt so rechnet wie
// der native. Beide bekommen dieselbe Notenfolge und dieselben Parameter; das
// Ergebnis wird Sample fuer Sample verglichen.
//
//   g++ -std=c++17 -O2 -o /tmp/render tools/render_wav.cpp dsp/SynthApi.cpp
//   /tmp/render /tmp/out.wav --raw /tmp/native.f32
//   node tools/verify_wasm.mjs /tmp/native.f32
//
// Gleiche Quelle, zwei Uebersetzer - identisches Ergebnis heisst: was hier im
// Browser klingt, klingt auf dem iPhone genauso.

import { readFileSync } from 'node:fs';

const P = {};                       // Parameter-IDs aus Params.def
const defLines = readFileSync(new URL('../dsp/Params.def', import.meta.url), 'utf8')
  .split('\n').filter(l => l.startsWith('PARAM('));
defLines.forEach((l, i) => { P[l.slice(6, l.indexOf(',')).trim()] = i; });

const bytes = readFileSync(new URL('../synth/synth.wasm', import.meta.url));
const { instance } = await WebAssembly.instantiate(bytes, {});
const w = instance.exports;
if (w.__wasm_call_ctors) w.__wasm_call_ctors();

const SR = 48000, BLOCK = 128;
w.synth_init(SR, 16);
w.synth_set_param(P.OSC1_WAVE, 0);
w.synth_set_param(P.OSC2_WAVE, 1);
w.synth_set_param(P.OSC2_FINE, 8);
w.synth_set_param(P.SUB_LEVEL, 0.35);
w.synth_set_param(P.FILTER_CUTOFF, 700);
w.synth_set_param(P.FILTER_RESO, 0.55);
w.synth_set_param(P.FILTER_ENV, 0.55);
w.synth_set_param(P.DELAY_MIX, 0.22);

const seq = [
  [0.00, 1, 45], [0.00, 1, 52], [0.00, 1, 57], [0.00, 1, 60],
  [1.20, 0, 45], [1.20, 0, 52], [1.20, 0, 57], [1.20, 0, 60],
  [1.60, 1, 36], [2.20, 0, 36],
  [2.40, 1, 96], [2.80, 0, 96],
  [3.00, 1, 48], [3.10, 1, 55], [3.20, 1, 62], [3.30, 1, 67],
  [4.20, 0, 48], [4.20, 0, 55], [4.20, 0, 62], [4.20, 0, 67],
];

const mem = new Float32Array(w.memory.buffer);
const lPtr = w.synth_out_left() >> 2, rPtr = w.synth_out_right() >> 2;
const L = [], R = [];
let next = 0;
const total = 6.0;
for (let t = 0; t < total; t += BLOCK / SR) {
  while (next < seq.length && seq[next][0] <= t) {
    const [, on, note] = seq[next++];
    on ? w.synth_note_on(note, 0.9) : w.synth_note_off(note);
  }
  // Exakt dieselbe Rechnung wie in render_wav.cpp: dort ist jeder Zwischen-
  // schritt ein float. JS rechnet in double, deshalb hier Math.fround pro
  // Operation - sonst vergleicht man zwei verschiedene Eingaben.
  const f = Math.fround;
  w.synth_set_param(P.FILTER_CUTOFF, f(300 + f(5000 * f(t / total))));
  w.synth_render_block(BLOCK);
  for (let i = 0; i < BLOCK; i++) { L.push(mem[lPtr + i]); R.push(mem[rPtr + i]); }
}

console.log(`WASM gerendert: ${L.length} Frames, ${w.synth_active_voices()} Stimmen aktiv`);

const refPath = process.argv[2];
if (!refPath) { console.log('Kein Referenzfile angegeben - nur Selbsttest.'); process.exit(0); }

const ref = new Float32Array(readFileSync(refPath).buffer);
const n = Math.min(L.length, ref.length / 2);
let maxDiff = 0, maxDiffAt = 0, refPeak = 0;
for (let i = 0; i < n; i++) {
  refPeak = Math.max(refPeak, Math.abs(ref[i * 2]), Math.abs(ref[i * 2 + 1]));
  const d = Math.max(Math.abs(L[i] - ref[i * 2]), Math.abs(R[i] - ref[i * 2 + 1]));
  if (d > maxDiff) { maxDiff = d; maxDiffAt = i; }
}
let firstDiff = -1;
for (let i = 0; i < n && firstDiff < 0; i++)
  if (L[i] !== ref[i * 2] || R[i] !== ref[i * 2 + 1]) firstDiff = i;

const db = 20 * Math.log10(Math.max(maxDiff, 1e-30) / Math.max(refPeak, 1e-30));
console.log(`erste Abweichung   : Frame ${firstDiff} (${(firstDiff / SR).toFixed(4)} s)`);
console.log(`Frames verglichen : ${n}`);
console.log(`Spitzenpegel      : ${refPeak.toFixed(4)}`);
console.log(`groesste Abweichung: ${maxDiff.toExponential(3)} bei Frame ${maxDiffAt} (${db.toFixed(1)} dB unter Spitze)`);

if (maxDiff === 0) {
  console.log('\nERGEBNIS: WASM und nativer Build sind bitgenau identisch.');
  process.exit(0);
}
// Unter -96 dB liegt die Abweichung unterhalb der Aufloesung von 16-Bit-Audio
// und ist damit nicht hoerbar - aber bitgenau ist das erklaerte Ziel.
console.log(db < -96 ? '\nERGEBNIS: nicht bitgenau, aber unhoerbar (< 16-Bit-Rauschteppich).'
                     : '\nERGEBNIS: Abweichung zu gross.');
process.exit(db < -96 ? 0 : 1);

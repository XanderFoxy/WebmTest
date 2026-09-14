// app.js - Oberflaeche und Ereignisse. Laeuft im normalen Thread; hier darf
// Speicher angefordert werden, hier passiert nichts Zeitkritisches. Der
// Audiothread bekommt nur kleine Zahlenpakete ueber den Port.

import { PARAMS, P, GROUPS } from './params.js';
import { PRESETS } from './presets.js';

const state = {
  ctx: null,
  node: null,
  values: Object.create(null),   // key -> aktueller Wert
  widgets: Object.create(null),  // key -> { update(value) }
  held: new Set(),
  octave: 0,
};

/* ------------------------------------------------------------- Audio-Start */

// Muss aus einer echten Nutzeraktion heraus laufen: iOS erlaubt Audio sonst
// nicht. Deshalb der Startknopf statt automatischem Autoplay.
async function startAudio() {
  const Ctx = window.AudioContext || window.webkitAudioContext;
  // 'interactive' bittet den Browser um die kleinste stabile Puffergroesse.
  const ctx = new Ctx({ latencyHint: 'interactive' });
  await ctx.resume();

  const [wasmBytes] = await Promise.all([
    fetch(new URL('./synth.wasm', import.meta.url)).then((r) => r.arrayBuffer()),
    ctx.audioWorklet.addModule(new URL('./worklet.js', import.meta.url)),
  ]);

  const node = new AudioWorkletNode(ctx, 'synth-processor', {
    numberOfInputs: 0,
    numberOfOutputs: 1,
    outputChannelCount: [2],
    processorOptions: { wasmBytes, maxVoices: 16 },
  });
  node.connect(ctx.destination);

  node.port.onmessage = (event) => {
    const msg = event.data;
    if (msg.type === 'meter') {
      meterFill.style.height = `${Math.min(100, msg.peak * 100)}%`;
      voiceOut.textContent = String(msg.voices).padStart(2, '0');
    }
  };

  state.ctx = ctx;
  state.node = node;

  // Alle aktuellen Reglerwerte in den Kern schieben.
  for (const p of PARAMS) send({ type: 'param', id: p.id, value: state.values[p.key] });

  showLatency();
  return ctx;
}

function send(message) {
  if (state.node) state.node.port.postMessage(message);
}

function showLatency() {
  const ctx = state.ctx;
  if (!ctx) return;
  // baseLatency = Puffer des Worklets, outputLatency = Weg bis zum Lautsprecher.
  const base = ctx.baseLatency || 0;
  const out = ctx.outputLatency || 0;
  const ms = (base + out) * 1000;
  latOut.textContent = ms > 0 ? `${ms.toFixed(1)} ms` : `${(base * 1000).toFixed(1)} ms`;
  srOut.textContent = `${(ctx.sampleRate / 1000).toFixed(1)} kHz`;
}

/* ----------------------------------------------------------- Parameterwerte */

function setValue(key, value, { silent = false } = {}) {
  const p = PARAMS[P[key]];
  const clamped = Math.min(p.max, Math.max(p.min, value));
  state.values[key] = clamped;
  if (!silent) send({ type: 'param', id: p.id, value: clamped });
  const widget = state.widgets[key];
  if (widget) widget.update(clamped);
}

// Normalisiert (0..1) <-> echter Wert. Gleiche Kurven wie in dsp/Params.h,
// damit ein Regler im Web genau dort steht wie derselbe Regler auf dem iPhone.
function fromNorm(p, n) {
  n = Math.min(1, Math.max(0, n));
  if (p.curve === 'exp') return p.min * Math.pow(p.max / p.min, n);
  if (p.curve === 'step') return Math.round(p.min + n * (p.max - p.min));
  return p.min + n * (p.max - p.min);
}

function toNorm(p, v) {
  v = Math.min(p.max, Math.max(p.min, v));
  if (p.curve === 'exp') return Math.log(v / p.min) / Math.log(p.max / p.min);
  return (v - p.min) / (p.max - p.min);
}

function formatValue(p, v) {
  if (p.choices) return p.choices[Math.round(v)] ?? String(v);
  if (p.unit === 's') return v < 1 ? `${Math.round(v * 1000)} ms` : `${v.toFixed(2)} s`;
  if (p.unit === 'Hz') return v >= 1000 ? `${(v / 1000).toFixed(2)} k` : `${v.toFixed(v < 10 ? 2 : 0)}`;
  if (p.unit === 'ct' || p.unit === 'HT') return `${v > 0 ? '+' : ''}${Math.round(v)}`;
  if (p.curve === 'step') return `${v > 0 ? '+' : ''}${Math.round(v)}`;
  return v.toFixed(2);
}

/* ----------------------------------------------------------------- Regler */

const ARC_START = -135;   // Grad
const ARC_SWEEP = 270;

function polar(cx, cy, r, deg) {
  const rad = ((deg - 90) * Math.PI) / 180;
  return [cx + r * Math.cos(rad), cy + r * Math.sin(rad)];
}

function arcPath(cx, cy, r, fromDeg, toDeg) {
  const [x0, y0] = polar(cx, cy, r, fromDeg);
  const [x1, y1] = polar(cx, cy, r, toDeg);
  const large = Math.abs(toDeg - fromDeg) > 180 ? 1 : 0;
  const sweep = toDeg >= fromDeg ? 1 : 0;
  return `M ${x0.toFixed(2)} ${y0.toFixed(2)} A ${r} ${r} 0 ${large} ${sweep} ${x1.toFixed(2)} ${y1.toFixed(2)}`;
}

function createKnob(p) {
  const wrap = document.createElement('div');
  wrap.className = 'knob';
  wrap.tabIndex = 0;
  wrap.setAttribute('role', 'slider');
  wrap.setAttribute('aria-label', `${p.group} ${p.label}`);
  wrap.setAttribute('aria-valuemin', String(p.min));
  wrap.setAttribute('aria-valuemax', String(p.max));

  // Bipolare Parameter (z.B. -1..+1) fuellen ab der Mitte statt ab links.
  const bipolar = p.min < 0 && p.max > 0 && Math.abs(p.min + p.max) < 1e-6;
  if (bipolar) wrap.classList.add('center');

  const R = 17, C = 23;
  wrap.innerHTML = `
    <svg viewBox="0 0 46 46" aria-hidden="true">
      <path class="track" fill="none" stroke-width="3" stroke-linecap="butt"
            d="${arcPath(C, C, R, ARC_START, ARC_START + ARC_SWEEP)}"></path>
      <path class="fill" fill="none" stroke-width="3" stroke-linecap="butt" d=""></path>
      <line class="pointer" x1="${C}" y1="${C}" x2="${C}" y2="${C - R + 3}"
            stroke-linecap="round" transform="rotate(0 ${C} ${C})"></line>
    </svg>
    <label>${p.label}</label>
    <output></output>`;

  const fill = wrap.querySelector('.fill');
  const pointer = wrap.querySelector('.pointer');
  const out = wrap.querySelector('output');

  function update(value) {
    const n = toNorm(p, value);
    const deg = ARC_START + n * ARC_SWEEP;
    const from = bipolar ? ARC_START + 0.5 * ARC_SWEEP : ARC_START;
    fill.setAttribute('d', Math.abs(deg - from) < 0.3 ? '' : arcPath(C, C, R, from, deg));
    pointer.setAttribute('transform', `rotate(${deg.toFixed(2)} ${C} ${C})`);
    out.textContent = formatValue(p, value);
    wrap.setAttribute('aria-valuenow', String(Number(value.toFixed(4))));
    wrap.setAttribute('aria-valuetext', formatValue(p, value));
  }

  // Ziehen: vertikal, 200 px fuer den vollen Weg. Shift = Feinabstimmung.
  let dragging = false, startY = 0, startNorm = 0;

  wrap.addEventListener('pointerdown', (e) => {
    dragging = true;
    startY = e.clientY;
    startNorm = toNorm(p, state.values[p.key]);
    wrap.setPointerCapture(e.pointerId);
    e.preventDefault();
  });

  wrap.addEventListener('pointermove', (e) => {
    if (!dragging) return;
    const scale = e.shiftKey ? 800 : 200;
    setValue(p.key, fromNorm(p, startNorm + (startY - e.clientY) / scale));
  });

  const end = () => { dragging = false; };
  wrap.addEventListener('pointerup', end);
  wrap.addEventListener('pointercancel', end);

  wrap.addEventListener('dblclick', () => setValue(p.key, p.def));

  wrap.addEventListener('keydown', (e) => {
    const step = e.shiftKey ? 0.002 : 0.02;
    if (e.key === 'ArrowUp' || e.key === 'ArrowRight') {
      setValue(p.key, fromNorm(p, toNorm(p, state.values[p.key]) + step));
    } else if (e.key === 'ArrowDown' || e.key === 'ArrowLeft') {
      setValue(p.key, fromNorm(p, toNorm(p, state.values[p.key]) - step));
    } else return;
    e.preventDefault();
  });

  state.widgets[p.key] = { update };
  return wrap;
}

function createChoice(p) {
  const wrap = document.createElement('div');
  wrap.className = 'choice';
  const label = document.createElement('label');
  label.textContent = p.label;
  const options = document.createElement('div');
  options.className = 'options';

  const buttons = p.choices.map((name, index) => {
    const b = document.createElement('button');
    b.type = 'button';
    b.textContent = name;
    b.addEventListener('click', () => setValue(p.key, index));
    options.appendChild(b);
    return b;
  });

  wrap.append(label, options);
  state.widgets[p.key] = {
    update(value) {
      const active = Math.round(value);
      buttons.forEach((b, i) => b.setAttribute('aria-pressed', String(i === active)));
    },
  };
  return wrap;
}

/* ---------------------------------------------------------------- Tastatur */

const WHITE_OFFSETS = [0, 2, 4, 5, 7, 9, 11];
const BLACK_OFFSETS = { 1: 0, 3: 1, 6: 3, 8: 4, 10: 5 };
const COMPUTER_KEYS = {
  KeyA: 0, KeyW: 1, KeyS: 2, KeyE: 3, KeyD: 4, KeyF: 5, KeyT: 6,
  KeyG: 7, KeyY: 8, KeyH: 9, KeyU: 10, KeyJ: 11, KeyK: 12, KeyO: 13,
  KeyL: 14, KeyP: 15, Semicolon: 16, Quote: 17,
};

function buildKeyboard(container, lowNote, octaves) {
  container.textContent = '';
  const whiteCount = octaves * 7;
  const whiteWidth = 100 / whiteCount;
  const elements = new Map();

  for (let o = 0; o < octaves; o++) {
    for (let i = 0; i < 7; i++) {
      const note = lowNote + o * 12 + WHITE_OFFSETS[i];
      const key = document.createElement('div');
      key.className = 'key white';
      key.style.left = `${(o * 7 + i) * whiteWidth}%`;
      key.style.width = `${whiteWidth}%`;
      key.dataset.note = String(note);
      if (WHITE_OFFSETS[i] === 0) key.textContent = `C${Math.floor(note / 12) - 1}`;
      container.appendChild(key);
      elements.set(note, key);
    }
  }
  for (let o = 0; o < octaves; o++) {
    for (const [semi, whiteIndex] of Object.entries(BLACK_OFFSETS)) {
      const note = lowNote + o * 12 + Number(semi);
      const key = document.createElement('div');
      key.className = 'key black';
      const w = whiteWidth * 0.62;
      key.style.left = `${(o * 7 + Number(whiteIndex) + 1) * whiteWidth - w / 2}%`;
      key.style.width = `${w}%`;
      key.dataset.note = String(note);
      container.appendChild(key);
      elements.set(note, key);
    }
  }
  return elements;
}

function noteOn(note, velocity = 0.85) {
  if (state.held.has(note)) return;
  state.held.add(note);
  send({ type: 'noteOn', note, velocity });
  const el = keyElements.get(note);
  if (el) el.classList.add('on');
}

function noteOff(note) {
  if (!state.held.delete(note)) return;
  send({ type: 'noteOff', note });
  const el = keyElements.get(note);
  if (el) el.classList.remove('on');
}

/* -------------------------------------------------------------- Aufbau UI */

const gate = document.getElementById('gate');
const startBtn = document.getElementById('startBtn');
const modules = document.getElementById('modules');
const keys = document.getElementById('keys');
const latOut = document.getElementById('lat');
const srOut = document.getElementById('sr');
const voiceOut = document.getElementById('voices');
const meterFill = document.getElementById('meterFill');
const presetBar = document.getElementById('presets');
const octDown = document.getElementById('octDown');
const octUp = document.getElementById('octUp');
const octLabel = document.getElementById('octLabel');
const panicBtn = document.getElementById('panicBtn');

for (const p of PARAMS) state.values[p.key] = p.def;

for (const [group, items] of Object.entries(GROUPS)) {
  const module = document.createElement('section');
  module.className = 'module';
  const title = document.createElement('h3');
  title.textContent = group;
  const controls = document.createElement('div');
  controls.className = 'controls';
  for (const p of items) controls.appendChild(p.choices ? createChoice(p) : createKnob(p));
  module.append(title, controls);
  modules.appendChild(module);
}

for (const p of PARAMS) state.widgets[p.key].update(p.def);

for (const preset of PRESETS) {
  const b = document.createElement('button');
  b.type = 'button';
  b.textContent = preset.name;
  b.addEventListener('click', () => {
    for (const p of PARAMS) setValue(p.key, preset.values[p.key] ?? p.def);
    [...presetBar.children].forEach((c) => c.classList.toggle('active', c === b));
  });
  presetBar.appendChild(b);
}

let keyElements = buildKeyboard(keys, 48, 3);

function rebuildKeyboard() {
  const low = 48 + state.octave * 12;
  keyElements = buildKeyboard(keys, Math.max(12, Math.min(96, low)), 3);
  octLabel.textContent = state.octave >= 0 ? `+${state.octave}` : String(state.octave);
}
rebuildKeyboard();

octDown.addEventListener('click', () => { state.octave = Math.max(-3, state.octave - 1); rebuildKeyboard(); });
octUp.addEventListener('click', () => { state.octave = Math.min(3, state.octave + 1); rebuildKeyboard(); });
panicBtn.addEventListener('click', () => { state.held.clear(); send({ type: 'panic' }); document.querySelectorAll('.key.on').forEach((k) => k.classList.remove('on')); });

/* ---------------------------------------------------- Zeigereingabe Keys */

const activePointers = new Map();   // pointerId -> note

function noteFromPoint(x, y) {
  const el = document.elementFromPoint(x, y);
  return el && el.dataset && el.dataset.note ? Number(el.dataset.note) : null;
}

keys.addEventListener('pointerdown', (e) => {
  const note = noteFromPoint(e.clientX, e.clientY);
  if (note === null) return;
  keys.setPointerCapture(e.pointerId);
  activePointers.set(e.pointerId, note);
  // Anschlagstaerke aus der vertikalen Trefferposition: unten = fester.
  const rect = keys.getBoundingClientRect();
  const rel = (e.clientY - rect.top) / rect.height;
  noteOn(note, Math.min(1, 0.45 + rel * 0.6));
  e.preventDefault();
});

keys.addEventListener('pointermove', (e) => {
  if (!activePointers.has(e.pointerId)) return;
  const note = noteFromPoint(e.clientX, e.clientY);
  const current = activePointers.get(e.pointerId);
  if (note !== null && note !== current) {   // Glissando
    noteOff(current);
    activePointers.set(e.pointerId, note);
    noteOn(note);
  }
});

function releasePointer(e) {
  const note = activePointers.get(e.pointerId);
  if (note === undefined) return;
  activePointers.delete(e.pointerId);
  noteOff(note);
}
keys.addEventListener('pointerup', releasePointer);
keys.addEventListener('pointercancel', releasePointer);
keys.addEventListener('lostpointercapture', releasePointer);

/* ------------------------------------------------------ Computertastatur */

window.addEventListener('keydown', (e) => {
  if (e.repeat || e.metaKey || e.ctrlKey || e.altKey) return;
  if (e.target instanceof HTMLElement && e.target.closest('.knob, button')) {
    if (e.code in COMPUTER_KEYS) { /* Noten trotzdem erlauben */ } else return;
  }
  if (e.code === 'KeyZ') { state.octave = Math.max(-3, state.octave - 1); rebuildKeyboard(); return; }
  if (e.code === 'KeyX') { state.octave = Math.min(3, state.octave + 1); rebuildKeyboard(); return; }
  const semi = COMPUTER_KEYS[e.code];
  if (semi === undefined) return;
  e.preventDefault();
  noteOn(48 + state.octave * 12 + semi);
});

window.addEventListener('keyup', (e) => {
  const semi = COMPUTER_KEYS[e.code];
  if (semi === undefined) return;
  noteOff(48 + state.octave * 12 + semi);
});

window.addEventListener('blur', () => {
  [...state.held].forEach(noteOff);
});

/* ------------------------------------------------------------------ MIDI */

async function setupMidi() {
  if (!navigator.requestMIDIAccess) return;
  try {
    const access = await navigator.requestMIDIAccess();
    const attach = (input) => {
      input.onmidimessage = ({ data }) => {
        const status = data[0] & 0xf0;
        if (status === 0x90 && data[2] > 0) noteOn(data[1], data[2] / 127);
        else if (status === 0x80 || status === 0x90) noteOff(data[1]);
        else if (status === 0xe0) {
          const bend = ((data[2] << 7) | data[1]) / 8192 - 1;
          send({ type: 'bend', value: bend });
        }
      };
    };
    access.inputs.forEach(attach);
    access.onstatechange = () => access.inputs.forEach(attach);
    if (access.inputs.size > 0) {
      document.getElementById('hint').textContent = `${access.inputs.size} MIDI-Geraet(e) verbunden`;
    }
  } catch {
    /* MIDI ist optional - ohne Berechtigung laeuft alles andere weiter. */
  }
}

/* ----------------------------------------------------------------- Start */

startBtn.addEventListener('click', async () => {
  startBtn.disabled = true;
  startBtn.textContent = 'Startet ...';
  try {
    await startAudio();
    gate.hidden = true;
    setupMidi();
  } catch (err) {
    startBtn.disabled = false;
    startBtn.textContent = 'Nochmal versuchen';
    document.getElementById('gateError').textContent = `Audio konnte nicht starten: ${err.message}`;
  }
});

// Nach Rueckkehr aus dem Hintergrund (iOS) den Kontext wieder aufwecken.
document.addEventListener('visibilitychange', () => {
  if (!document.hidden && state.ctx && state.ctx.state === 'suspended') state.ctx.resume();
});

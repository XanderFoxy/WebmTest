// worklet.js - laeuft im Audio-Renderthread des Browsers.
//
// Wichtig ist, was hier NICHT passiert: kein Speicher anfordern, keine Objekte
// erzeugen, kein JSON, kein await. Der Audiothread hat pro 128-Sample-Block
// etwa 2,7 ms Zeit; eine einzige Garbage-Collection darin ist ein hoerbarer
// Aussetzer. Deshalb wird nur ein vorbereiteter WASM-Speicherbereich gelesen.
//
// Ereignisse (Noten, Regler) kommen ueber den Port als kleine Zahlenpakete und
// werden zu Blockbeginn abgearbeitet.

class SynthProcessor extends AudioWorkletProcessor {
  constructor(options) {
    super();
    const { wasmBytes, maxVoices } = options.processorOptions;

    // Synchrones Kompilieren ist im Worklet erlaubt (und bei 20 KB sofort da).
    const module = new WebAssembly.Module(wasmBytes);
    this.w = new WebAssembly.Instance(module, {}).exports;
    if (this.w.__wasm_call_ctors) this.w.__wasm_call_ctors();

    this.w.synth_init(sampleRate, maxVoices || 16);

    // Sichten auf den WASM-Speicher. Einmal erzeugt, danach nur noch gelesen.
    this.heap = new Float32Array(this.w.memory.buffer);
    this.left = this.w.synth_out_left() >> 2;
    this.right = this.w.synth_out_right() >> 2;

    this.pending = [];
    this.port.onmessage = (event) => this.pending.push(event.data);

    this.frameCount = 0;
    this.ready = true;
    this.port.postMessage({ type: 'ready', sampleRate });
  }

  handle(message) {
    const w = this.w;
    switch (message.type) {
      case 'noteOn':    w.synth_note_on(message.note, message.velocity); break;
      case 'noteOff':   w.synth_note_off(message.note); break;
      case 'param':     w.synth_set_param(message.id, message.value); break;
      case 'bend':      w.synth_pitch_bend(message.value); break;
      case 'allOff':    w.synth_all_notes_off(); break;
      case 'panic':     w.synth_panic(); break;
      default: break;
    }
  }

  process(inputs, outputs) {
    const messages = this.pending;
    for (let i = 0; i < messages.length; i++) this.handle(messages[i]);
    messages.length = 0;

    const out = outputs[0];
    const outL = out[0];
    const outR = out.length > 1 ? out[1] : out[0];
    const frames = outL.length;

    this.w.synth_render_block(frames);

    // Direkt aus dem WASM-Speicher in die Ausgabepuffer kopieren.
    const heap = this.heap;
    const l = this.left;
    const r = this.right;
    for (let i = 0; i < frames; i++) {
      outL[i] = heap[l + i];
      outR[i] = heap[r + i];
    }

    // Etwa 20-mal pro Sekunde Zustand an die Oberflaeche melden. Selten genug,
    // um den Audiothread nicht zu belasten.
    this.frameCount += frames;
    if (this.frameCount >= sampleRate / 20) {
      this.frameCount = 0;
      this.port.postMessage({
        type: 'meter',
        peak: this.w.synth_peak_level(),
        voices: this.w.synth_active_voices(),
      });
    }
    return true;
  }
}

registerProcessor('synth-processor', SynthProcessor);

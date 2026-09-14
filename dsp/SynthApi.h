// SynthApi.h - schmale C-Schnittstelle um SynthEngine.
//
// Bewusst reines C-ABI: WebAssembly ruft genau diese Funktionen auf, Swift
// ebenso (ueber einen Bridging-Header). Beide Plattformen teilen sich damit
// denselben Klang - Bit fuer Bit dieselbe Rechnung.

#pragma once
#ifdef __cplusplus
extern "C" {
#endif

#define SYNTH_BLOCK 128   // Frames pro Aufruf im Web (AudioWorklet-Quantum)

void  synth_init(float sampleRate, int maxVoices);
void  synth_note_on(int note, float velocity);
void  synth_note_off(int note);
void  synth_all_notes_off(void);
void  synth_panic(void);
void  synth_pitch_bend(float normalized);     /* -1 .. +1 */
void  synth_set_param(int id, float value);   /* echter Wert (Hz, s, ...)   */
void  synth_set_param_norm(int id, float n);  /* Reglerwert 0 .. 1          */
float synth_get_param(int id);
int   synth_num_params(void);
int   synth_active_voices(void);
float synth_peak_level(void);

/* Blockverarbeitung mit eigenen Puffern (iOS/nativ). */
void  synth_process(float* left, float* right, int frames);

/* Feste Puffer fuer WebAssembly: JS liest direkt aus dem WASM-Speicher,
   ohne Kopie und ohne Allokation pro Block. */
float* synth_out_left(void);
float* synth_out_right(void);
void   synth_render_block(int frames);

#ifdef __cplusplus
}
#endif

#include "SynthApi.h"
#include "SynthEngine.h"

namespace {
// Statische Instanz: keine Allokation, Lebensdauer = Programmlaufzeit.
dsp::SynthEngine gEngine;
float gOutL[SYNTH_BLOCK];
float gOutR[SYNTH_BLOCK];
}  // namespace

extern "C" {

void synth_init(float sampleRate, int maxVoices) {
    gEngine.prepare(sampleRate, maxVoices <= 0 ? dsp::kMaxVoices : maxVoices);
    for (int i = 0; i < SYNTH_BLOCK; ++i) { gOutL[i] = 0.0f; gOutR[i] = 0.0f; }
}

void  synth_note_on(int note, float velocity) { gEngine.noteOn(note, velocity); }
void  synth_note_off(int note)                { gEngine.noteOff(note); }
void  synth_all_notes_off(void)               { gEngine.allNotesOff(); }
void  synth_panic(void)                       { gEngine.panic(); }
void  synth_pitch_bend(float n)               { gEngine.setPitchBend(n); }
void  synth_set_param(int id, float v)        { gEngine.setParam(id, v); }
void  synth_set_param_norm(int id, float n)   { gEngine.setParamNormalized(id, n); }
float synth_get_param(int id)                 { return gEngine.getParam(id); }
int   synth_num_params(void)                  { return dsp::NUM_PARAMS; }
int   synth_active_voices(void)               { return gEngine.activeVoices(); }
float synth_peak_level(void)                  { return gEngine.peakLevel(); }

void synth_process(float* left, float* right, int frames) {
    gEngine.process(left, right, frames);
}

float* synth_out_left(void)  { return gOutL; }
float* synth_out_right(void) { return gOutR; }

void synth_render_block(int frames) {
    if (frames > SYNTH_BLOCK) frames = SYNTH_BLOCK;
    gEngine.process(gOutL, gOutR, frames);
}

}  // extern "C"

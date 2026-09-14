// SynthEngine.h - Stimmenverwaltung, Modulation, Summierung, Master.
//
// Echtzeit-Regeln, die dieser Kern durchgaengig einhaelt:
//   * keine Allokation, keine Sperren, keine Systemaufrufe im Audiopfad
//   * fester Speicher, im Voraus dimensioniert
//   * alle Zustaende werden gegen NaN/Denormals abgesichert
// Genau das erlaubt spaeter auf iOS eine Puffergroesse von 128 Samples
// (~2,7 ms) - unterhalb der Wahrnehmungsschwelle beim Spielen.

#pragma once
#include "Delay.h"
#include "Lfo.h"
#include "Params.h"
#include "Voice.h"

namespace dsp {

constexpr int kMaxVoices = 16;

class SynthEngine {
public:
    void prepare(float sr, int maxVoices = kMaxVoices) {
        sampleRate_ = sr > 0.0f ? sr : 48000.0f;
        voiceCount_ = maxVoices < 1 ? 1 : (maxVoices > kMaxVoices ? kMaxVoices : maxVoices);

        for (int i = 0; i < kMaxVoices; ++i) {
            voices_[i].prepare(sampleRate_);
            // Unterschiedliche Rauschquellen pro Stimme - sonst summieren sich
            // 16 identische Rauschsignale zu einem korrelierten, lauten Signal.
            voices_[i].noise.seed(0x9E3779B9u * (uint32_t)(i + 1) + 12345u);
        }
        lfo_.prepare(sampleRate_);
        delay_.prepare(sampleRate_);

        const ParamInfo* t = paramTable();
        for (int i = 0; i < NUM_PARAMS; ++i) { target_[i] = t[i].def; current_[i] = t[i].def; }

        // Parameterglaettung laeuft im Steuertakt, die Zeitkonstante bezieht
        // sich daher auf sr/kControlBlock statt auf die Samplerate.
        const float controlRate = sampleRate_ / (float)kControlBlock;
        smoothCoef_ = 1.0f - expf_(-1.0f / maxf(1.0f, controlRate * 0.012f));  // 12 ms
        bendSemis_ = 0.0f; ageCounter_ = 0; heldCount_ = 0;
        applyEnvelopes();
    }

    void setParam(int id, float value) {
        if (id < 0 || id >= NUM_PARAMS) return;
        const ParamInfo& p = paramInfo(id);
        value = clampf(value, p.lo, p.hi);
        target_[id] = value;
        if (p.curve == CURVE_STEP) current_[id] = value;   // Schalter springen sofort
        if (id >= P_FENV_ATTACK && id <= P_AENV_RELEASE) { current_[id] = value; applyEnvelopes(); }
    }

    float getParam(int id) const {
        return (id < 0 || id >= NUM_PARAMS) ? 0.0f : target_[id];
    }

    void setParamNormalized(int id, float norm) { setParam(id, paramFromNorm(id, norm)); }

    void noteOn(int note, float velocity) {
        if (note < 0 || note > 127) return;
        velocity = clampf(velocity, 0.0f, 1.0f);
        if (velocity <= 0.0f) { noteOff(note); return; }

        const int mode = (int)current_[P_MONO_MODE];   // 0 poly, 1 mono, 2 legato
        heldCount_++;

        if (mode != 0) {
            Voice& v = voices_[0];
            const bool legatoGlide = (mode == 2) && v.isActive() && heldCount_ > 1;
            if (legatoGlide) v.glideTo(note);
            else             v.start(note, velocity, current_[P_GLIDE], mode == 1, current_[P_VEL_AMOUNT]);
            v.age = ++ageCounter_;
            v.setPan(0.5f);
            return;
        }

        Voice& v = allocateVoice(note);
        v.start(note, velocity, current_[P_GLIDE], true, current_[P_VEL_AMOUNT]);
        v.age = ++ageCounter_;
        // Panorama aus der Tonhoehe: tiefe Toene links, hohe rechts.
        v.setPan(clampf(0.5f + current_[P_STEREO_SPREAD] * ((float)note - 60.0f) / 48.0f, 0.0f, 1.0f));
    }

    void noteOff(int note) {
        if (heldCount_ > 0) heldCount_--;
        for (int i = 0; i < voiceCount_; ++i)
            if (voices_[i].note == note && voices_[i].held) voices_[i].release();
    }

    void allNotesOff() {
        heldCount_ = 0;
        for (int i = 0; i < kMaxVoices; ++i) voices_[i].release();
    }

    void panic() {
        heldCount_ = 0;
        for (int i = 0; i < kMaxVoices; ++i) voices_[i].kill();
        delay_.prepare(sampleRate_);
    }

    void setPitchBend(float normalized) {   // -1 .. +1
        bendSemis_ = clampf(normalized, -1.0f, 1.0f) * current_[P_BEND_RANGE];
    }

    int activeVoices() const {
        int n = 0;
        for (int i = 0; i < voiceCount_; ++i) if (voices_[i].isActive()) n++;
        return n;
    }

    float peakLevel() const { return peak_; }

    void process(float* outL, float* outR, int frames) {
        const float* p = current_;
        float peak = 0.0f;
        int done = 0;

        while (done < frames) {
            const int len = (frames - done) < kControlBlock ? (frames - done) : kControlBlock;

            // ---- Steuertakt: einmal pro Block ----------------------------
            smoothParams();
            lfo_.setRate(p[P_LFO_RATE]);
            const float lfoValue = lfo_.next((int)p[P_LFO_WAVE]);
            // Cutoff einmal global in Halbtoene wandeln statt je Stimme.
            const float cutBaseSemis = 12.0f * log2f_(maxf(20.0f, p[P_FILTER_CUTOFF]) * (1.0f / 440.0f)) + 69.0f;

            for (int i = 0; i < voiceCount_; ++i)
                if (voices_[i].isActive())
                    voices_[i].updateControl(p, lfoValue, bendSemis_, cutBaseSemis, len);

            const float delayTime = p[P_DELAY_TIME];
            const float delayFb   = p[P_DELAY_FEEDBACK];
            const float delayMix  = p[P_DELAY_MIX];
            const float drive     = 1.0f + p[P_MASTER_DRIVE] * 6.0f;
            const float vol       = p[P_MASTER_VOLUME];

            // ---- Audiotakt: jedes Sample ---------------------------------
            for (int n = 0; n < len; ++n) {
                float l = 0.0f, r = 0.0f;
                for (int i = 0; i < voiceCount_; ++i) {
                    Voice& v = voices_[i];
                    if (!v.isActive()) continue;
                    float vl, vr;
                    v.renderSample(p, vl, vr);
                    l += vl; r += vr;
                }

                float dl, dr;
                delay_.process(l, r, delayTime, delayFb, delayMix, dl, dr);

                l = sanitize(tanhf_(dl * drive) * vol);
                r = sanitize(tanhf_(dr * drive) * vol);
                outL[done + n] = l;
                outR[done + n] = r;

                const float a = maxf(fabsf_(l), fabsf_(r));
                if (a > peak) peak = a;
            }
            done += len;
        }

        // Peak-Anzeige mit Nachleuchten, damit die UI nicht flackert.
        peak_ = peak > peak_ ? peak : peak_ * 0.82f + peak * 0.18f;
    }

private:
    void applyEnvelopes() {
        for (int i = 0; i < kMaxVoices; ++i) {
            Voice& v = voices_[i];
            v.ampEnv.setAttack(current_[P_AENV_ATTACK]);
            v.ampEnv.setDecay(current_[P_AENV_DECAY]);
            v.ampEnv.setSustain(current_[P_AENV_SUSTAIN]);
            v.ampEnv.setRelease(current_[P_AENV_RELEASE]);
            v.filtEnv.setAttack(current_[P_FENV_ATTACK]);
            v.filtEnv.setDecay(current_[P_FENV_DECAY]);
            v.filtEnv.setSustain(current_[P_FENV_SUSTAIN]);
            v.filtEnv.setRelease(current_[P_FENV_RELEASE]);
        }
    }

    inline void smoothParams() {
        for (int i = 0; i < NUM_PARAMS; ++i)
            current_[i] += smoothCoef_ * (target_[i] - current_[i]);
    }

    // Stimmenvergabe: gleiche Note wiederverwenden, sonst freie Stimme, sonst
    // die aelteste bereits losgelassene, sonst die insgesamt aelteste.
    Voice& allocateVoice(int note) {
        for (int i = 0; i < voiceCount_; ++i)
            if (voices_[i].note == note && voices_[i].isActive()) return voices_[i];
        for (int i = 0; i < voiceCount_; ++i)
            if (!voices_[i].isActive()) return voices_[i];

        int best = 0; uint32_t bestAge = 0xFFFFFFFFu; bool foundReleased = false;
        for (int i = 0; i < voiceCount_; ++i) {
            const bool released = !voices_[i].held;
            if (released && !foundReleased) { foundReleased = true; bestAge = 0xFFFFFFFFu; }
            if (released == foundReleased && voices_[i].age < bestAge) { bestAge = voices_[i].age; best = i; }
        }
        return voices_[best];
    }

    Voice       voices_[kMaxVoices];
    Lfo         lfo_;
    StereoDelay delay_;
    float       target_[NUM_PARAMS]  = {};
    float       current_[NUM_PARAMS] = {};
    float       sampleRate_ = 0.0f;   // Startwerte kommen aus prepare()
    float       smoothCoef_ = 0.0f;
    float       bendSemis_  = 0.0f;
    float       peak_       = 0.0f;
    int         voiceCount_ = 0;
    int         heldCount_  = 0;
    uint32_t    ageCounter_ = 0;
};

}  // namespace dsp

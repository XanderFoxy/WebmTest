// Envelope.h - ADSR mit analogem (exponentiellem) Verlauf.
//
// Jede Phase laeuft als Ein-Pol-Filter auf ein Ziel zu. Attack zielt bewusst
// ueber 1.0 hinaus und bricht bei 1.0 ab - das ergibt die gekruemmte, schnelle
// Anschlagsflanke echter Analogsynths statt einer geraden Rampe.

#pragma once
#include "DspMath.h"

namespace dsp {

struct Envelope {
    enum Stage : int { IDLE = 0, ATTACK, DECAY, SUSTAIN, RELEASE };

    Stage stage = IDLE;
    float value = 0.0f;
    float sampleRate = 0.0f;
    float attackCoef = 0, decayCoef = 0, releaseCoef = 0;
    float sustain = 0.0f;

    static constexpr float kAttackTarget = 1.35f;   // Ueberschwinger
    static constexpr float kFloor        = 1.0e-4f; // Ende des Release (-80 dB)

    // Ein Ein-Pol-Verlauf erreicht sein Ziel nie exakt, nur asymptotisch. Damit
    // "Release = 0,25 s" auch 0,25 s bis zur Stille bedeutet (und nicht das
    // Zehnfache), wird die Zeitkonstante durch die Anzahl der Tau-Schritte
    // geteilt, die bis zum jeweiligen Abbruchkriterium noetig sind.
    static constexpr float kAttackTaus = 1.35f;   // ln(1.35 / 0.35)
    static constexpr float kDecayTaus  = 9.21f;   // ln(1 / 1e-4)
    static constexpr float kReleaseTaus= 9.21f;

    void prepare(float sr) {
        sampleRate = sr > 0.0f ? sr : 48000.0f;
        stage = IDLE; value = 0.0f; sustain = 0.7f;
        setAttack(0.005f); setDecay(0.3f); setRelease(0.2f);
    }

    static inline float coefFor(float seconds, float taus, float sr) {
        const float n = maxf(1.0f, seconds * sr);
        return clampf(1.0f - expf_(-taus / n), 0.0f, 1.0f);
    }

    void setAttack(float s)  { attackCoef  = coefFor(maxf(s, 0.0002f), kAttackTaus,  sampleRate); }
    void setDecay(float s)   { decayCoef   = coefFor(maxf(s, 0.0002f), kDecayTaus,   sampleRate); }
    void setRelease(float s) { releaseCoef = coefFor(maxf(s, 0.0002f), kReleaseTaus, sampleRate); }
    void setSustain(float s) { sustain = clampf(s, 0.0f, 1.0f); }

    void noteOn()  { stage = ATTACK; }
    void noteOff() { if (stage != IDLE) stage = RELEASE; }
    void kill()    { stage = IDLE; value = 0.0f; }

    inline bool isActive() const { return stage != IDLE; }

    inline float next() {
        switch (stage) {
            case ATTACK:
                value += attackCoef * (kAttackTarget - value);
                if (value >= 1.0f) { value = 1.0f; stage = DECAY; }
                break;
            case DECAY:
                value += decayCoef * (sustain - value);
                if (value - sustain < 1.0e-4f) { value = sustain; stage = SUSTAIN; }
                break;
            case SUSTAIN:
                value = sustain;
                if (sustain <= 0.0f) { stage = IDLE; value = 0.0f; }
                break;
            case RELEASE:
                value += releaseCoef * (0.0f - value);
                if (value < kFloor) { value = 0.0f; stage = IDLE; }
                break;
            default:
                value = 0.0f;
        }
        return value;
    }
};

}  // namespace dsp

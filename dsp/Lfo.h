// Lfo.h - globaler Niederfrequenz-Oszillator fuer Modulation.
#pragma once
#include "DspMath.h"

namespace dsp {

enum LfoWave : int { LFO_SINE = 0, LFO_TRI = 1, LFO_SQUARE = 2, LFO_SH = 3 };

struct Lfo {
    float phase = 0.0f, inc = 0.0f, sampleRate = 0.0f;
    float shValue = 0.0f;
    uint32_t rng = 0;   // wird in prepare() gesetzt, siehe Noise

    void prepare(float sr) {
        sampleRate = sr > 0.0f ? sr : 48000.0f;
        phase = 0.0f; rng = 0x9E3779B9u;
    }
    void setRate(float hz) { inc = clampf(hz, 0.001f, 100.0f) / sampleRate; }

    inline float next(int wave) {
        phase += inc;
        bool wrapped = false;
        if (phase >= 1.0f) { phase -= 1.0f; wrapped = true; }

        switch (wave) {
            case LFO_TRI:    return 4.0f * fabsf_(phase - 0.5f) - 1.0f;
            case LFO_SQUARE: return phase < 0.5f ? 1.0f : -1.0f;
            case LFO_SH:
                if (wrapped) {   // bei jedem Zyklus ein neuer Zufallswert
                    if (rng == 0) rng = 0x9E3779B9u;
                    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
                    shValue = (float)(int32_t)rng * 4.6566129e-10f;
                }
                return shValue;
            default:         return sinTurns(phase);
        }
    }
};

}  // namespace dsp

// Oscillator.h - Antialiasing-Oszillator (PolyBLEP).
//
// Eine naiv erzeugte Saegezahn- oder Rechteckwelle hat an jedem Sprung
// unendlich viele Obertoene; alles oberhalb der Nyquist-Frequenz faltet sich
// als Aliasing zurueck in den hoerbaren Bereich und klingt schmutzig.
// PolyBLEP legt an jede Sprungstelle ein kurzes Korrekturpolynom und
// unterdrueckt das Aliasing um ~40 dB - bei vernachlaessigbarer Rechenlast.

#pragma once
#include "DspMath.h"

namespace dsp {

enum Waveform : int { WAVE_SAW = 0, WAVE_SQUARE = 1, WAVE_TRIANGLE = 2, WAVE_SINE = 3 };

struct Oscillator {
    float phase = 0.0f;      // [0,1)
    float inc   = 0.0f;      // Phase pro Sample
    float triState = 0.0f;   // Integrator fuer die Dreieckwelle

    void reset(float startPhase = 0.0f) { phase = startPhase; triState = 0.0f; }

    inline void setFrequency(float hz, float sampleRate) {
        inc = clampf(hz, 0.0f, sampleRate * 0.5f) / sampleRate;
    }

    // Korrekturterm an einer Sprungstelle; t ist der Abstand zur Flanke in Samples.
    static inline float polyBlep(float t, float dt) {
        if (t < dt) { t /= dt;        return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    inline float next(int wave, float pulseWidth) {
        const float dt = inc;
        phase += dt;
        if (phase >= 1.0f) phase -= 1.0f;

        switch (wave) {
            case WAVE_SINE:
                return sinTurns(phase);

            case WAVE_SAW: {
                float v = 2.0f * phase - 1.0f;
                return v - polyBlep(phase, dt);
            }

            case WAVE_SQUARE: {
                const float pw = clampf(pulseWidth, 0.05f, 0.95f);
                float v = phase < pw ? 1.0f : -1.0f;
                v += polyBlep(phase, dt);                                 // Flanke bei 0
                float t2 = phase - pw; if (t2 < 0.0f) t2 += 1.0f;
                v -= polyBlep(t2, dt);                                    // Flanke bei pw
                return v;
            }

            default: {  // WAVE_TRIANGLE: integriertes Rechteck -> saubere Flanken
                float sq = phase < 0.5f ? 1.0f : -1.0f;
                sq += polyBlep(phase, dt);
                float t2 = phase - 0.5f; if (t2 < 0.0f) t2 += 1.0f;
                sq -= polyBlep(t2, dt);
                // Leaky Integrator: 0.999 verhindert DC-Drift bei tiefen Toenen.
                triState = 0.999f * triState + dt * sq;
                return triState * 4.0f;
            }
        }
    }
};

// Weisses Rauschen, 32-Bit-Xorshift - schnell und ohne Bibliothek.
struct Noise {
    // Startwert 0 ist erlaubt und wird beim ersten Aufruf ersetzt: dadurch ist
    // die gesamte Struktur nullinitialisierbar und landet im WASM-Build im
    // Nullspeicher statt als Kilobyte im Datensegment (siehe build_wasm.sh).
    uint32_t state = 0;
    inline void seed(uint32_t s) { state = s ? s : 0x1234567u; }
    inline float next() {
        if (state == 0) state = 0x1234567u;
        state ^= state << 13; state ^= state >> 17; state ^= state << 5;
        return (float)(int32_t)state * 4.6566129e-10f;   // -> [-1,1)
    }
};

}  // namespace dsp

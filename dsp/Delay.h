// Delay.h - Stereo-Delay mit Daempfung in der Rueckkopplung.
//
// Der Puffer liegt statisch im Datensegment: kein malloc, keine Allokation im
// Audio-Callback. Genau diese Regel haelt die Latenz niedrig - eine einzige
// Speicheranforderung im Echtzeit-Thread kann einen Buffer-Underrun ausloesen.

#pragma once
#include "DspMath.h"

namespace dsp {

constexpr int kMaxDelaySamples = 96000;   // 2 s bei 48 kHz

struct StereoDelay {
    float bufL[kMaxDelaySamples] = {};
    float bufR[kMaxDelaySamples] = {};
    int   writePos = 0;
    float sampleRate = 0.0f;
    Smoother timeL, timeR;
    float dampL = 0.0f, dampR = 0.0f;

    void prepare(float sr) {
        sampleRate = sr > 0.0f ? sr : 48000.0f;
        writePos = 0;
        dampL = dampR = 0.0f;
        for (int i = 0; i < kMaxDelaySamples; ++i) { bufL[i] = 0.0f; bufR[i] = 0.0f; }
        timeL.setup(sr, 120.0f);   // traege Zeitaenderung -> Tape-artiges Ziehen
        timeR.setup(sr, 120.0f);
        timeL.reset(0.28f * sr);
        timeR.reset(0.28f * sr * 1.5f);
    }

    inline float readAt(const float* buf, float delaySamples) const {
        float pos = (float)writePos - delaySamples;
        while (pos < 0.0f) pos += (float)kMaxDelaySamples;
        const int   i0 = (int)pos;
        const float fr = pos - (float)i0;
        const int   i1 = (i0 + 1) % kMaxDelaySamples;
        return buf[i0] + fr * (buf[i1] - buf[i0]);   // lineare Interpolation
    }

    // timeSeconds/feedback/mix kommen bereits geglaettet aus der Engine.
    inline void process(float inL, float inR, float timeSeconds, float feedback,
                        float mix, float& outL, float& outR) {
        const float maxT = (float)(kMaxDelaySamples - 4);
        timeL.target = clampf(timeSeconds * sampleRate, 8.0f, maxT);
        timeR.target = clampf(timeSeconds * 1.5f * sampleRate, 8.0f, maxT);

        const float dL = readAt(bufL, timeL.next());
        const float dR = readAt(bufR, timeR.next());

        // Hoehen in der Schleife sanft abrollen, sonst werden Wiederholungen schrill.
        dampL += 0.35f * (dL - dampL);
        dampR += 0.35f * (dR - dampR);

        // Kreuz-Rueckkopplung: die Wiederholungen wandern zwischen den Seiten.
        bufL[writePos] = sanitize(inL + dampR * feedback);
        bufR[writePos] = sanitize(inR + dampL * feedback);
        writePos = (writePos + 1) % kMaxDelaySamples;

        outL = inL + dL * mix;
        outR = inR + dR * mix;
    }
};

}  // namespace dsp

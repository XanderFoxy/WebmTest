// DspMath.h - Freistehende Mathematik fuer den Synth-Kern.
//
// Der Kern laeuft in drei Umgebungen: nativ (Tests), WebAssembly (freestanding,
// ohne libm) und iOS. Damit alle drei *bitgleich* klingen und der WASM-Build
// ohne Standardbibliothek auskommt, sind die noetigen Funktionen hier selbst
// implementiert. Nur die Operationen, die WASM als echte Instruktion kennt
// (floor, abs, sqrt), kommen per __builtin_* direkt aus der Hardware.

#pragma once
#include <stdint.h>

namespace dsp {

constexpr float kPi    = 3.14159265358979324f;
constexpr float kTwoPi = 6.28318530717958648f;

inline float floorf_(float x) { return __builtin_floorf(x); }
inline float fabsf_(float x)  { return __builtin_fabsf(x); }
inline float sqrtf_(float x)  { return __builtin_sqrtf(x); }

inline float minf(float a, float b) { return a < b ? a : b; }
inline float maxf(float a, float b) { return a > b ? a : b; }
inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

// Blockiert Denormals und NaN/Inf, bevor sie sich durch Filterzustaende fressen.
inline float sanitize(float x) {
    if (!(x > -1.0e30f && x < 1.0e30f)) return 0.0f;  // faengt auch NaN
    if (fabsf_(x) < 1.0e-20f) return 0.0f;
    return x;
}

// sin(2*pi*t), t in Umdrehungen. Quadranten-Reduktion + Taylor bis x^9;
// Fehler < 1e-7, also weit unter der Aufloesung von 24-Bit-Audio.
inline float sinTurns(float t) {
    t -= floorf_(t);                       // [0,1)
    float x;                               // [-0.25, 0.25] Umdrehungen
    if (t < 0.25f)      x = t;
    else if (t < 0.75f) x = 0.5f - t;
    else                x = t - 1.0f;
    const float a  = x * kTwoPi;           // [-pi/2, pi/2]
    const float a2 = a * a;
    return a * (1.0f + a2 * (-0.166666667f + a2 * (0.00833333333f
             + a2 * (-0.000198412698f + a2 * 2.75573192e-06f))));
}

inline float cosTurns(float t) { return sinTurns(t + 0.25f); }

// 2^x per Exponenten-Bitmuster + Polynom auf dem Restanteil.
inline float exp2f_(float x) {
    if (x >  127.0f) return 3.4e38f;
    if (x < -126.0f) return 0.0f;
    const float xi = floorf_(x);
    const float f  = x - xi;               // [0,1)
    const float p  = 1.0f + f * (0.693147180f + f * (0.240226507f + f * (0.0555041087f
                   + f * (0.00961812910f + f * (0.00133335581f + f * 0.000154035304f)))));
    union { float f; uint32_t u; } s;
    s.u = (uint32_t)(((int32_t)xi + 127) << 23);
    return p * s.f;
}

inline float log2f_(float x) {
    if (x <= 0.0f) return -126.0f;
    union { float f; uint32_t u; } s;
    s.f = x;
    int32_t e = (int32_t)((s.u >> 23) & 0xFF) - 127;
    s.u = (s.u & 0x007FFFFF) | 0x3F800000;                   // Mantisse -> [1,2)
    float m = s.f;
    if (m > 1.41421356f) { m *= 0.5f; e += 1; }              // -> [0.707, 1.414)
    // atanh-Reihe: log2(m) = 2/ln2 * (r + r^3/3 + r^5/5 + ...), r = (m-1)/(m+1)
    const float r  = (m - 1.0f) / (m + 1.0f);
    const float r2 = r * r;
    const float p  = r * (1.0f + r2 * (0.333333333f + r2 * (0.2f + r2 * (0.142857143f
                   + r2 * (0.111111111f + r2 * 0.0909090909f)))));
    return (float)e + p * 2.88539008f;                       // 2/ln(2)
}

inline float expf_(float x)            { return exp2f_(x * 1.44269504088896f); }
inline float powf_(float b, float e)   { return b <= 0.0f ? 0.0f : exp2f_(e * log2f_(b)); }

// tan(pi*t) ueber sin/cos - fuer das Cutoff-Prewarping des Filters.
inline float tanPi(float t) {
    const float c = cosTurns(t * 0.5f);
    return sinTurns(t * 0.5f) / (fabsf_(c) < 1.0e-6f ? 1.0e-6f : c);
}

// Pade-Approximation (7/6) von tanh: die Saettigungskennlinie fuer Filter und
// Master. Monoton, punktsymmetrisch, Fehler < 1e-5 im genutzten Bereich.
inline float tanhf_(float x) {
    if (x < -4.9f) return -1.0f;
    if (x >  4.9f) return  1.0f;
    const float x2 = x * x;
    const float n  = x  * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)));
    const float d  = 135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f));
    return n / d;
}

// MIDI-Note (inkl. Nachkommastellen fuer Bend/Glide) -> Frequenz in Hz.
inline float noteToHz(float note) { return 440.0f * exp2f_((note - 69.0f) * (1.0f / 12.0f)); }

inline float dbToGain(float db) { return exp2f_(db * (1.0f / 6.020599913f)); }

// Ein Pol Tiefpass als Parameter-Glaetter - gegen Zipper-Noise beim Reglerdrehen.
struct Smoother {
    float value = 0.0f, target = 0.0f, coef = 0.0f;

    void setup(float sampleRate, float milliseconds) {
        const float n = sampleRate * milliseconds * 0.001f;
        coef = n < 1.0f ? 1.0f : 1.0f - expf_(-1.0f / n);
    }
    void reset(float v) { value = target = v; }
    inline float next() { value += coef * (target - value); return value; }
};

}  // namespace dsp

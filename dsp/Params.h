// Params.h - Enum + Metadaten-Tabelle, erzeugt aus Params.def.
#pragma once
#include "DspMath.h"

namespace dsp {

enum Curve : int { CURVE_LIN = 0, CURVE_EXP = 1, CURVE_STEP = 2 };

enum ParamId : int {
#define PARAM(ID, key, label, lo, hi, def, curve, group) P_##ID,
#include "Params.def"
#undef PARAM
    NUM_PARAMS
};

struct ParamInfo {
    const char* key;
    const char* label;
    const char* group;
    float lo, hi, def;
    int   curve;
};

inline const ParamInfo* paramTable() {
    static const ParamInfo table[NUM_PARAMS] = {
#define PARAM(ID, key, label, lo, hi, def, curve, group) { key, label, group, lo, hi, def, curve },
#include "Params.def"
#undef PARAM
    };
    return table;
}

inline const ParamInfo& paramInfo(int id) { return paramTable()[id]; }

// Normalisiert (0..1, wie ein Regler) <-> echter Wert (Hz, Sekunden, ...).
inline float paramFromNorm(int id, float n) {
    const ParamInfo& p = paramInfo(id);
    n = clampf(n, 0.0f, 1.0f);
    switch (p.curve) {
        case CURVE_EXP:  return p.lo * exp2f_(n * log2f_(p.hi / p.lo));
        case CURVE_STEP: return floorf_(p.lo + n * (p.hi - p.lo) + 0.5f);
        default:         return p.lo + n * (p.hi - p.lo);
    }
}

inline float paramToNorm(int id, float v) {
    const ParamInfo& p = paramInfo(id);
    v = clampf(v, p.lo, p.hi);
    if (p.curve == CURVE_EXP) return log2f_(v / p.lo) / log2f_(p.hi / p.lo);
    return (v - p.lo) / (p.hi - p.lo);
}

}  // namespace dsp

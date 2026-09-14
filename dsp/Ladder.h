// Ladder.h - 4-poliger Tiefpass im Moog-Stil, nullverzoegertes Feedback (ZDF).
//
// Klassische digitale Ladder-Filter setzen ein Sample Verzoegerung in die
// Resonanzschleife - das verstimmt die Resonanzfrequenz bei hohem Cutoff und
// kann bei starker Resonanz explodieren. Diese Variante (nach Zavalishin,
// "The Art of VA Filter Design") loest die Schleife algebraisch pro Sample auf:
// Cutoff bleibt ueber den ganzen Bereich stimmig.
//
// Stabilitaet: ein lineares Ladder-Filter schwingt ab k = 4 auf und waechst
// darueber unbegrenzt. Echte Analogfilter begrenzen sich selbst, weil die
// Transistoren in der Schleife saettigen. Das bildet hier kEff nach - die
// Rueckkopplung wird mit steigender Amplitude weicher. Dadurch stellt sich
// eine endliche Selbstoszillation ein statt eines Ueberlaufs, und das Filter
// bleibt fuer jede Eingangsamplitude beschraenkt.

#pragma once
#include "DspMath.h"

namespace dsp {

struct LadderFilter {
    float s1 = 0, s2 = 0, s3 = 0, s4 = 0;   // Integratorzustaende
    float G = 0.0f;                          // Stufen-Koeffizient g/(1+g)
    float k = 0.0f;                          // Resonanz-Rueckkopplung 0..4.2
    float drive = 0.0f;
    float last = 0.0f;                       // y4 des Vorsamples (fuer kEff)
    float sampleRate = 0.0f;

    // Alle Felder starten auf 0; die gueltigen Startwerte setzt prepare().
    void reset() { s1 = s2 = s3 = s4 = last = 0.0f; }
    void prepare(float sr) {
        sampleRate = sr > 0.0f ? sr : 48000.0f;
        drive = 1.0f;
        G = gForCutoff(1000.0f, sampleRate);
        reset();
    }

    // Direkt gesetzter Koeffizient - die Engine rechnet ihn im Steuertakt aus
    // und interpoliert ihn ueber den Block. Spart tan() pro Sample.
    inline void setG(float g) { G = g; }

    // Prewarping gleicht die Frequenzstauchung der Bilinear-Transformation aus.
    static inline float gForCutoff(float cutoffHz, float sampleRate) {
        const float fc = clampf(cutoffHz, 10.0f, sampleRate * 0.45f);
        const float g  = tanPi(fc / sampleRate);
        return g / (1.0f + g);
    }

    inline void setCutoff(float cutoffHz) { G = gForCutoff(cutoffHz, sampleRate); }
    inline void setResonance(float r) { k = clampf(r, 0.0f, 1.0f) * 4.2f; }
    inline void setDrive(float d)     { drive = 1.0f + clampf(d, 0.0f, 1.0f) * 7.0f; }

    inline float process(float x) {
        const float g1 = 1.0f - G;
        const float G2 = G * G, G4 = G2 * G2;
        // Beitrag der gespeicherten Zustaende an den Ausgang der 4. Stufe.
        const float S = G2 * G * g1 * s1 + G2 * g1 * s2 + G * g1 * s3 + g1 * s4;

        // Saettigende Rueckkopplung: je lauter die Schleife schwingt, desto
        // weicher wird sie - damit ist das Ergebnis immer beschraenkt.
        const float kEff = k / (1.0f + 0.5f * last * last);

        const float xd = tanhf_(x * drive);
        float y4 = (G4 * xd + S) / (1.0f + kEff * G4);
        const float u = xd - kEff * y4;

        // Stufen vorwaerts rechnen und Zustaende nachfuehren.
        const float y1 = G * (u  - s1) + s1;  s1 = 2.0f * y1 - s1;
        const float y2 = G * (y1 - s2) + s2;  s2 = 2.0f * y2 - s2;
        const float y3 = G * (y2 - s3) + s3;  s3 = 2.0f * y3 - s3;
        y4             = G * (y3 - s4) + s4;  s4 = 2.0f * y4 - s4;

        s1 = sanitize(s1); s2 = sanitize(s2); s3 = sanitize(s3); s4 = sanitize(s4);
        last = y4;

        // Resonanz frisst Grundpegel - hier teilweise zurueckgeben. Bezug ist
        // kEff, nicht k: waehrend die Schleife saettigt, faellt auch die
        // Kompensation zurueck, statt den Pegel zusaetzlich aufzublasen.
        return y4 * (1.0f + kEff * 0.25f);
    }
};

}  // namespace dsp

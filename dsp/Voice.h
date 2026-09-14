// Voice.h - eine Stimme: 2 Oszillatoren + Sub + Rauschen -> Ladder -> VCA.
//
// Aufteilung in zwei Taktraten, wie in professionellen Synths ueblich:
//
//   Steuertakt (alle kControlBlock Samples, hier 3 kHz)
//     Alles Teure und langsam Veraenderliche: Tonhoehe -> Frequenz (exp2),
//     Cutoff -> Filterkoeffizient (tan). Ergebnis sind Zielwerte.
//
//   Audiotakt (jedes Sample)
//     Oszillatoren, Filter, Huellkurven. Die im Steuertakt berechneten Werte
//     werden linear dorthin interpoliert - deshalb entstehen keine Stufen,
//     obwohl nur alle 16 Samples neu gerechnet wird.
//
// Das kostet etwa ein Achtel der Rechenzeit einer rein sample-weisen Variante
// und ist der Unterschied zwischen "laeuft auf dem iPhone" und "knackt".

#pragma once
#include "Envelope.h"
#include "Ladder.h"
#include "Oscillator.h"
#include "Params.h"

namespace dsp {

constexpr int kControlBlock = 16;   // Samples pro Steuerschritt

struct Voice {
    Oscillator osc1, osc2, sub;
    Noise      noise;
    LadderFilter filter;
    Envelope   ampEnv, filtEnv;
    Smoother   pitchGlide;           // laeuft im Steuertakt

    int   note      = 0;             // gespielte MIDI-Note, -1 = frei
    float velocity  = 0.0f;
    float velGain   = 0.0f;
    float panL = 0.0f, panR = 0.0f;  // einmal pro Note berechnet
    bool  held      = false;
    bool  snap      = false;         // beim Notenstart nicht interpolieren
    uint32_t age    = 0;             // Reihenfolge fuer Voice-Stealing

    // Interpolierte Groessen: Wert + Schrittweite pro Sample
    float inc1 = 0, inc2 = 0, incSub = 0, g = 0;
    float dInc1 = 0, dInc2 = 0, dIncSub = 0, dG = 0;
    float pw1 = 0, pw2 = 0;

    float sampleRate = 0.0f;   // alle Startwerte setzt prepare()

    void prepare(float sr) {
        sampleRate = sr > 0.0f ? sr : 48000.0f;
        velocity = velGain = 1.0f;
        pw1 = pw2 = 0.5f;
        snap = true;
        setPan(0.5f);
        noise.seed(0x1234567u);
        filter.prepare(sr);
        ampEnv.prepare(sr);
        filtEnv.prepare(sr);
        pitchGlide.setup(sr / (float)kControlBlock, 1.0f);
        osc1.reset(0.0f);
        osc2.reset(0.37f);           // versetzte Startphasen: weniger Ausloeschung
        sub.reset(0.11f);
        note = -1; held = false;
        inc1 = inc2 = incSub = 0.0f; dInc1 = dInc2 = dIncSub = dG = 0.0f;
        g = 0.5f;
    }

    inline bool isActive() const { return ampEnv.isActive(); }

    void start(int midiNote, float vel, float glideSeconds, bool retrigger, float velAmount) {
        note     = midiNote;
        velocity = vel;
        velGain  = 1.0f - velAmount * (1.0f - vel);
        held     = true;

        if (retrigger || !ampEnv.isActive()) {
            pitchGlide.reset((float)midiNote);
            filter.reset();
            osc1.reset(0.0f); osc2.reset(0.37f); sub.reset(0.11f);
        }
        // Glide im Steuertakt: die Zeitkonstante bezieht sich auf sr/kControlBlock.
        pitchGlide.setup(sampleRate / (float)kControlBlock, maxf(0.1f, glideSeconds * 1000.0f));
        if (glideSeconds <= 0.0f) pitchGlide.reset((float)midiNote);
        pitchGlide.target = (float)midiNote;

        snap = true;    // erste Note nicht von der vorigen Tonhoehe heraufgleiten
        ampEnv.noteOn();
        filtEnv.noteOn();
    }

    void glideTo(int midiNote) { note = midiNote; pitchGlide.target = (float)midiNote; }

    void setPan(float pan) {
        // Gleichleistungs-Panning, einmal pro Note statt einmal pro Sample.
        const float ang = clampf(pan, 0.0f, 1.0f) * 0.25f;   // 0..90 Grad
        panL = cosTurns(ang);
        panR = sinTurns(ang);
    }

    void release() { held = false; ampEnv.noteOff(); filtEnv.noteOff(); }
    void kill()    { held = false; ampEnv.kill();   filtEnv.kill(); note = -1; }

    // Steuertakt: Zielwerte berechnen und Interpolationsschritte setzen.
    // cutBaseSemis ist der Cutoff der Engine, bereits in Halbtoenen - so muss
    // hier nur noch addiert statt logarithmiert werden.
    void updateControl(const float* p, float lfoValue, float bendSemis,
                       float cutBaseSemis, int blockLen) {
        const float invLen = 1.0f / (float)blockLen;

        const float basePitch = pitchGlide.next() + bendSemis + lfoValue * p[P_LFO_PITCH];

        pw1 = clampf(p[P_OSC1_PW] + lfoValue * p[P_LFO_PW] * 0.45f, 0.05f, 0.95f);
        pw2 = clampf(p[P_OSC2_PW] + lfoValue * p[P_LFO_PW] * 0.45f, 0.05f, 0.95f);

        const float n1 = basePitch + p[P_OSC1_OCTAVE] * 12.0f + p[P_OSC1_SEMI] + p[P_OSC1_FINE] * 0.01f;
        const float n2 = basePitch + p[P_OSC2_OCTAVE] * 12.0f + p[P_OSC2_SEMI] + p[P_OSC2_FINE] * 0.01f;
        const float nyq = sampleRate * 0.5f;

        const float t1 = clampf(noteToHz(n1),               0.0f, nyq) / sampleRate;
        const float t2 = clampf(noteToHz(n2),               0.0f, nyq) / sampleRate;
        const float ts = clampf(noteToHz(basePitch - 12.0f), 0.0f, nyq) / sampleRate;

        // Cutoff in Halbtoenen rechnen und erst am Ende wandeln - so bleibt das
        // Filterverhalten ueber die gesamte Tastatur musikalisch gleich.
        float cutSemis = cutBaseSemis;
        cutSemis += filtEnv.value * p[P_FILTER_ENV] * 84.0f;
        cutSemis += ((float)(note < 0 ? 60 : note) - 60.0f) * p[P_FILTER_KEY];
        cutSemis += lfoValue * p[P_LFO_CUTOFF] * 48.0f;
        const float tg = LadderFilter::gForCutoff(noteToHz(cutSemis), sampleRate);

        if (snap) {   // Notenstart: direkt auf den Zielwert, keine Rampe
            inc1 = t1; inc2 = t2; incSub = ts; g = tg;
            dInc1 = dInc2 = dIncSub = dG = 0.0f;
            snap = false;
        } else {
            dInc1   = (t1 - inc1)   * invLen;
            dInc2   = (t2 - inc2)   * invLen;
            dIncSub = (ts - incSub) * invLen;
            dG      = (tg - g)      * invLen;
        }

        filter.setResonance(p[P_FILTER_RESO]);
        filter.setDrive(p[P_FILTER_DRIVE]);
    }

    inline float renderSample(const float* p, float& outL, float& outR) {
        const float amp = ampEnv.next();
        filtEnv.next();
        if (!ampEnv.isActive()) { note = -1; outL = outR = 0.0f; return 0.0f; }

        inc1 += dInc1; inc2 += dInc2; incSub += dIncSub; g += dG;
        osc1.inc = inc1; osc2.inc = inc2; sub.inc = incSub;
        filter.setG(g);

        float mix = osc1.next((int)p[P_OSC1_WAVE], pw1) * p[P_OSC1_LEVEL]
                  + osc2.next((int)p[P_OSC2_WAVE], pw2) * p[P_OSC2_LEVEL]
                  + sub.next(WAVE_SQUARE, 0.5f)         * p[P_SUB_LEVEL]
                  + noise.next()                        * p[P_NOISE_LEVEL] * 0.7f;
        mix *= 0.45f;   // Headroom, damit vier volle Quellen nicht clippen

        const float s = filter.process(mix) * amp * velGain;
        outL = s * panL;
        outR = s * panR;
        return s;
    }
};

}  // namespace dsp

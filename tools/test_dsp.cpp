// test_dsp.cpp - Messende Testsuite fuer den Synth-Kern.
//
// Ein Synthesizer laesst sich nicht "durch Hinsehen" verifizieren. Diese Tests
// messen stattdessen: Huellkurvenzeiten in Millisekunden, Aliasing-Abstand in
// Dezibel, Filterstabilitaet bei voller Resonanz, Stimmenverwaltung unter
// Ueberlast. Sie laufen ohne Soundkarte und eignen sich damit fuer CI.
//
//   g++ -std=c++17 -O2 tools/test_dsp.cpp dsp/SynthApi.cpp -o test_dsp && ./test_dsp

#include "../dsp/SynthEngine.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <ctime>
#include <algorithm>

static int gFailures = 0;

static void check(bool ok, const char* name, const char* detail = "") {
    std::printf("  [%s] %s %s\n", ok ? " OK " : "FEHL", name, detail);
    if (!ok) gFailures++;
}

// ---------------------------------------------------------------- kleine FFT
static void fft(std::vector<double>& re, std::vector<double>& im) {
    const size_t n = re.size();
    for (size_t i = 1, j = 0; i < n; ++i) {          // Bit-Reversal
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); }
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = -2.0 * M_PI / (double)len;
        for (size_t i = 0; i < n; i += len) {
            for (size_t k = 0; k < len / 2; ++k) {
                const double w = ang * (double)k, wr = std::cos(w), wi = std::sin(w);
                const size_t a = i + k, b = a + len / 2;
                const double xr = re[b] * wr - im[b] * wi;
                const double xi = re[b] * wi + im[b] * wr;
                re[b] = re[a] - xr; im[b] = im[a] - xi;
                re[a] += xr;        im[a] += xi;
            }
        }
    }
}

// ------------------------------------------------------- Huellkurven-Timing
static double measureStageTime(float attack, float release, bool measureRelease) {
    const float sr = 48000.0f;
    dsp::Envelope e;
    e.prepare(sr);
    e.setAttack(attack); e.setDecay(10.0f); e.setSustain(1.0f); e.setRelease(release);
    e.noteOn();
    int n = 0;
    const int limit = (int)(sr * 30.0f);
    while (e.value < 0.999f && n < limit) { e.next(); n++; }
    if (!measureRelease) return (double)n / sr;
    e.noteOff();
    int m = 0;
    while (e.isActive() && m < limit) { e.next(); m++; }
    return (double)m / sr;
}

static void testEnvelopes() {
    std::printf("Huellkurven-Zeiten (Soll = eingestellter Wert)\n");
    struct { float t; const char* label; } cases[] = {{0.005f, "5 ms"}, {0.05f, "50 ms"}, {0.5f, "500 ms"}};
    for (auto& c : cases) {
        const double a = measureStageTime(c.t, 0.2f, false);
        char buf[128];
        std::snprintf(buf, sizeof buf, "Attack %s -> gemessen %.1f ms", c.label, a * 1000.0);
        check(a > c.t * 0.75 && a < c.t * 1.3, "Attack-Zeit", buf);
    }
    for (auto& c : cases) {
        const double r = measureStageTime(0.001f, c.t, true);
        char buf[128];
        std::snprintf(buf, sizeof buf, "Release %s -> gemessen %.1f ms", c.label, r * 1000.0);
        check(r > c.t * 0.75 && r < c.t * 1.3, "Release-Zeit", buf);
    }
}

// --------------------------------------------------------- Aliasing-Abstand
// Ein Saegezahn bei 2093 Hz (MIDI 96) hat bis 24 kHz nur ~11 echte Obertoene.
// Alles andere im Spektrum ist Aliasing. Gemessen wird der Abstand zwischen
// dem Grundton und der staerksten nicht-harmonischen Komponente.
static double aliasFloorDb(int wave, int note) {
    const float sr = 48000.0f;
    const size_t N = 32768;
    dsp::SynthEngine e;
    e.prepare(sr, 4);
    e.setParam(dsp::P_OSC1_WAVE, (float)wave);
    e.setParam(dsp::P_OSC1_LEVEL, 1.0f);
    e.setParam(dsp::P_OSC2_LEVEL, 0.0f);
    e.setParam(dsp::P_SUB_LEVEL, 0.0f);
    e.setParam(dsp::P_NOISE_LEVEL, 0.0f);
    e.setParam(dsp::P_FILTER_CUTOFF, 20000.0f);
    e.setParam(dsp::P_FILTER_RESO, 0.0f);
    e.setParam(dsp::P_FILTER_DRIVE, 0.0f);
    e.setParam(dsp::P_FILTER_ENV, 0.0f);
    e.setParam(dsp::P_FILTER_KEY, 0.0f);
    e.setParam(dsp::P_DELAY_MIX, 0.0f);
    e.setParam(dsp::P_MASTER_DRIVE, 0.0f);
    e.setParam(dsp::P_AENV_ATTACK, 0.001f);
    e.setParam(dsp::P_AENV_SUSTAIN, 1.0f);
    e.setParam(dsp::P_STEREO_SPREAD, 0.0f);
    e.noteOn(note, 1.0f);

    std::vector<float> l(N + 8192), r(N + 8192);
    e.process(l.data(), r.data(), (int)l.size());     // Einschwingen inklusive

    std::vector<double> re(N), im(N, 0.0);
    for (size_t i = 0; i < N; ++i) {
        const double w = 0.5 - 0.5 * std::cos(2.0 * M_PI * (double)i / (double)(N - 1));  // Hann
        re[i] = (double)l[i + 8192] * w;
    }
    fft(re, im);

    const double f0 = 440.0 * std::pow(2.0, (note - 69) / 12.0);
    const double binHz = sr / (double)N;
    double fundamental = 0.0, worstAlias = 0.0;
    for (size_t k = 2; k < N / 2; ++k) {
        const double mag = std::sqrt(re[k] * re[k] + im[k] * im[k]);
        const double hz  = (double)k * binHz;
        const double ratio = hz / f0;
        const double nearestHarm = std::round(ratio);
        const bool isHarmonic = nearestHarm >= 1.0 && std::fabs(ratio - nearestHarm) < (3.0 * binHz / f0);
        if (nearestHarm == 1.0 && isHarmonic) fundamental = std::max(fundamental, mag);
        else if (!isHarmonic && hz > 60.0)    worstAlias  = std::max(worstAlias, mag);
    }
    return 20.0 * std::log10(worstAlias / std::max(1e-30, fundamental));
}

static void testAliasing() {
    std::printf("Aliasing-Abstand bei hohen Toenen (negativer = besser)\n");
    struct { int wave; const char* name; } waves[] = {{0, "Saegezahn"}, {1, "Rechteck"}, {2, "Dreieck"}};
    for (auto& w : waves) {
        const double db = aliasFloorDb(w.wave, 96);   // MIDI 96 = 2093 Hz
        char buf[128];
        std::snprintf(buf, sizeof buf, "%s @2093 Hz: %.1f dB unter dem Grundton", w.name, db);
        check(db < -40.0, "Aliasing", buf);
    }
}

// ------------------------------------------------------------- Filter-Stress
static void testFilterStability() {
    std::printf("Filterstabilitaet\n");
    const float sr = 48000.0f;
    dsp::LadderFilter f;
    f.prepare(sr);
    f.setResonance(1.0f);      // maximale Resonanz
    f.setDrive(1.0f);
    dsp::Noise noise;
    bool finite = true; float peak = 0.0f;
    for (int i = 0; i < 480000; ++i) {                 // 10 s
        f.setCutoff(20.0f + 19000.0f * (float)(i % 48000) / 48000.0f);   // voller Sweep
        const float y = f.process(noise.next() * 2.0f);
        if (!std::isfinite(y)) { finite = false; break; }
        peak = std::max(peak, std::fabs(y));
    }
    char buf[128];
    std::snprintf(buf, sizeof buf, "voller Cutoff-Sweep bei Resonanz 1.0, Spitze %.2f", peak);
    check(finite && peak < 20.0f, "keine Instabilitaet", buf);
}

// ------------------------------------------------------- Stimmen & Stille
static void testVoiceManagement() {
    std::printf("Stimmenverwaltung\n");
    dsp::SynthEngine e;
    e.prepare(48000.0f, 16);
    std::vector<float> l(512), r(512);

    e.process(l.data(), r.data(), 512);
    bool silent = true;
    for (int i = 0; i < 512; ++i) if (l[i] != 0.0f || r[i] != 0.0f) silent = false;
    check(silent, "Stille ohne Noten", "exakt 0.0, kein Grundrauschen");

    for (int n = 36; n < 36 + 24; ++n) e.noteOn(n, 0.8f);    // 24 Noten auf 16 Stimmen
    e.process(l.data(), r.data(), 512);
    char buf[128];
    std::snprintf(buf, sizeof buf, "24 Noten -> %d Stimmen aktiv (Limit 16)", e.activeVoices());
    check(e.activeVoices() <= 16, "Voice-Stealing haelt das Limit", buf);

    bool finite = true;
    for (int b = 0; b < 200; ++b) {
        e.process(l.data(), r.data(), 512);
        for (int i = 0; i < 512; ++i) if (!std::isfinite(l[i]) || !std::isfinite(r[i])) finite = false;
    }
    check(finite, "Ausgang bleibt endlich", "2 s Vollast ohne NaN/Inf");

    for (int n = 36; n < 36 + 24; ++n) e.noteOff(n);
    for (int b = 0; b < 400; ++b) e.process(l.data(), r.data(), 512);
    std::snprintf(buf, sizeof buf, "nach Release: %d Stimmen aktiv", e.activeVoices());
    check(e.activeVoices() == 0, "Stimmen werden freigegeben", buf);

    e.panic();
    check(e.activeVoices() == 0, "Panic stoppt alles", "");
}

// ------------------------------------------------------------- Rechenlast
static void testPerformance() {
    std::printf("Rechenlast\n");
    const float sr = 48000.0f;
    dsp::SynthEngine e;
    e.prepare(sr, 16);
    for (int n = 48; n < 64; ++n) e.noteOn(n, 0.9f);       // alle 16 Stimmen
    std::vector<float> l(128), r(128);
    const int blocks = 48000 * 10 / 128;                   // 10 s Audio
    const clock_t t0 = clock();
    for (int b = 0; b < blocks; ++b) e.process(l.data(), r.data(), 128);
    const double secs = (double)(clock() - t0) / CLOCKS_PER_SEC;
    const double realtime = 10.0 / secs;
    char buf[160];
    std::snprintf(buf, sizeof buf,
                  "16 Stimmen: %.0fx Echtzeit auf dieser CPU (%.1f %% eines Kerns)",
                  realtime, 100.0 / realtime);
    check(realtime > 20.0, "Reserve fuer mobile CPUs", buf);
}

int main() {
    std::printf("\n=== DSP-Testsuite ===\n\n");
    testEnvelopes();      std::printf("\n");
    testAliasing();       std::printf("\n");
    testFilterStability();std::printf("\n");
    testVoiceManagement();std::printf("\n");
    testPerformance();    std::printf("\n");
    std::printf("=== %s ===\n\n", gFailures == 0 ? "alle Tests bestanden" : "FEHLER VORHANDEN");
    return gFailures == 0 ? 0 : 1;
}

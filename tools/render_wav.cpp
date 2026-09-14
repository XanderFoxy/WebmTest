// render_wav.cpp - Offline-Renderer zum Pruefen des DSP-Kerns.
//
// Der Kern laesst sich so ohne Soundkarte, ohne Browser und ohne iPhone
// testen: Noten rein, WAV raus, messbar. Das ist die schnellste Art,
// Regressionen zu finden - eine Datei, ein diff.
//
//   g++ -std=c++17 -O2 -I dsp tools/render_wav.cpp dsp/SynthApi.cpp -o render
//   ./render out.wav

#include "../dsp/SynthApi.h"
#include "../dsp/Params.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>

static void writeWav(const char* path, const std::vector<float>& l,
                     const std::vector<float>& r, int sampleRate) {
    const uint32_t frames = (uint32_t)l.size();
    const uint16_t channels = 2, bits = 16;
    const uint32_t dataBytes = frames * channels * (bits / 8);
    FILE* f = fopen(path, "wb");
    if (!f) { std::printf("Kann %s nicht schreiben\n", path); return; }

    auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
    fwrite("RIFF", 1, 4, f); u32(36 + dataBytes); fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); u32(16); u16(1); u16(channels);
    u32((uint32_t)sampleRate); u32((uint32_t)sampleRate * channels * bits / 8);
    u16(channels * bits / 8); u16(bits);
    fwrite("data", 1, 4, f); u32(dataBytes);

    for (uint32_t i = 0; i < frames; ++i) {
        for (int c = 0; c < 2; ++c) {
            float v = (c == 0 ? l[i] : r[i]);
            if (v >  1.0f) v =  1.0f;
            if (v < -1.0f) v = -1.0f;
            int16_t s = (int16_t)(v * 32767.0f);
            fwrite(&s, 2, 1, f);
        }
    }
    fclose(f);
    std::printf("%s geschrieben: %.2f s, %d Hz\n", path, (double)frames / sampleRate, sampleRate);
}

// Die Referenzsequenz. tools/verify_wasm.mjs spielt exakt dieselbe Folge im
// WebAssembly-Build ab und vergleicht Sample fuer Sample - damit ist belegt,
// dass Web und nativer Build denselben Kern identisch rechnen.
int main(int argc, char** argv) {
    const char* out = argc > 1 ? argv[1] : "out.wav";
    const char* raw = nullptr;
    for (int i = 1; i < argc - 1; ++i)
        if (std::strcmp(argv[i], "--raw") == 0) raw = argv[i + 1];
    const int sr = 48000;
    synth_init((float)sr, 16);

    // Ein Patch, der alle Baugruppen gleichzeitig belastet.
    synth_set_param(dsp::P_OSC1_WAVE, 0);      // Saegezahn
    synth_set_param(dsp::P_OSC2_WAVE, 1);      // Rechteck
    synth_set_param(dsp::P_OSC2_FINE, 8);      // leichte Verstimmung -> Schwebung
    synth_set_param(dsp::P_SUB_LEVEL, 0.35f);
    synth_set_param(dsp::P_FILTER_CUTOFF, 700);
    synth_set_param(dsp::P_FILTER_RESO, 0.55f);
    synth_set_param(dsp::P_FILTER_ENV, 0.55f);
    synth_set_param(dsp::P_DELAY_MIX, 0.22f);

    std::vector<float> L, R;
    float bl[SYNTH_BLOCK], br[SYNTH_BLOCK];

    struct Ev { double t; bool on; int note; };
    const Ev seq[] = {
        {0.00, true, 45}, {0.00, true, 52}, {0.00, true, 57}, {0.00, true, 60},   // Akkord
        {1.20, false,45}, {1.20, false,52}, {1.20, false,57}, {1.20, false,60},
        {1.60, true, 36}, {2.20, false,36},                                       // tiefer Bass
        {2.40, true, 96}, {2.80, false,96},                                       // hohe Note (Aliasing-Test)
        {3.00, true, 48}, {3.10, true, 55}, {3.20, true, 62}, {3.30, true, 67},
        {4.20, false,48}, {4.20, false,55}, {4.20, false,62}, {4.20, false,67},
    };
    const int nEv = (int)(sizeof(seq) / sizeof(seq[0]));

    const double total = 6.0;
    int next = 0;
    for (double t = 0.0; t < total; t += (double)SYNTH_BLOCK / sr) {
        while (next < nEv && seq[next].t <= t) {
            if (seq[next].on) synth_note_on(seq[next].note, 0.9f);
            else              synth_note_off(seq[next].note);
            next++;
        }
        // Filter langsam oeffnen - prueft Parameterglaettung und Filterstabilitaet.
        synth_set_param(dsp::P_FILTER_CUTOFF, 300.0f + 5000.0f * (float)(t / total));

        synth_process(bl, br, SYNTH_BLOCK);
        L.insert(L.end(), bl, bl + SYNTH_BLOCK);
        R.insert(R.end(), br, br + SYNTH_BLOCK);
    }

    writeWav(out, L, R, sr);
    if (raw) {   // rohe float32-Paare fuer den Vergleich mit dem WASM-Build
        FILE* f = fopen(raw, "wb");
        if (f) {
            for (size_t i = 0; i < L.size(); ++i) { fwrite(&L[i], 4, 1, f); fwrite(&R[i], 4, 1, f); }
            fclose(f);
            std::printf("%s geschrieben: %zu Frames roh\n", raw, L.size());
        }
    }
    std::printf("Stimmen am Ende aktiv: %d\n", synth_active_voices());
    return 0;
}

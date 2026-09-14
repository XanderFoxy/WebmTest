# DaXFoXe Synth

Ein subtraktiver Synthesizer mit einem DSP-Kern in portablem C++17. Derselbe
Kern läuft im Browser (WebAssembly + AudioWorklet) und später nativ auf iOS
(CoreAudio) — nachweislich bitgenau gleich.

Der ursprüngliche WebM-Transparenztest im Wurzelverzeichnis (`index.html`,
`Slice11.webm`) bleibt unverändert; der Synthesizer liegt vollständig in
eigenen Ordnern.

```
dsp/     C++-Kern — die einzige Stelle, an der Klang entsteht
synth/   Webversion (WASM, AudioWorklet, Oberfläche)
ios/     Swift-App, die denselben Kern nativ einbindet
tools/   Tests, Offline-Renderer, Parametergenerator
```

## Warum diese Aufteilung

Die Frage war: „richtig funktioniert, ohne Latenz, später im App Store". Diese
drei Anforderungen ziehen in verschiedene Richtungen:

| Weg | Latenz | App Store |
|---|---|---|
| Web Audio im Browser | 20–50 ms auf iOS Safari | nicht als App |
| Webseite in eine App gewrappt | unverändert 20–50 ms | oft abgelehnt (Richtlinie 4.2) |
| **Nativ CoreAudio** | **5–10 ms** | **ja** |

Deshalb steckt die gesamte Klangerzeugung in C++ und nicht in JavaScript. Die
Webversion ist die schnelle Werkbank zum Hören und Ausprobieren, die iOS-App
das Ziel — und beide rechnen dieselben Zeilen Code.

## Der Kern

Portables C++17, freistehend: keine Standardbibliothek, keine libm, **keine
Speicheranforderung zur Laufzeit**. Das ist keine Sparsamkeit um ihrer selbst
willen — ein `malloc` im Audio-Callback kann eine Bearbeitungsfrist von 2,7 ms
reißen, und das hört man als Knacken.

| Datei | Inhalt |
|---|---|
| `DspMath.h` | sin/exp/log/tan/tanh selbst implementiert, damit alle Plattformen identisch rechnen |
| `Oscillator.h` | Sägezahn, Rechteck, Dreieck, Sinus mit PolyBLEP-Antialiasing |
| `Ladder.h` | 4-poliger Moog-Tiefpass, nullverzögertes Feedback, selbstbegrenzende Resonanz |
| `Envelope.h` | ADSR, exponentiell, Zeiten entsprechen den eingestellten Werten |
| `Lfo.h`, `Delay.h` | Modulation und Stereo-Delay |
| `Voice.h` | eine Stimme: 2 Oszillatoren + Sub + Rauschen → Filter → VCA |
| `SynthEngine.h` | 16 Stimmen, Stimmenvergabe, Master |
| `SynthApi.h/.cpp` | C-Schnittstelle für WASM und Swift |
| `Params.def` | **alle 42 Parameter, genau einmal definiert** |

`Params.def` ist die einzige Quelle der Wahrheit. C++ liest sie per X-Makro,
`tools/gen_params.py` erzeugt daraus `synth/params.js` und
`ios/Synth/Params.swift`. Eine Oberfläche kann damit keinen Parameter kennen,
den der Kern nicht hat.

### Zwei Taktraten

Teure Rechnungen (Tonhöhe → Frequenz, Cutoff → Filterkoeffizient) laufen alle
16 Samples, die Ergebnisse werden linear auf den Audiotakt interpoliert. Das
kostet ein Viertel der Rechenzeit einer rein sampleweisen Fassung, ohne hörbare
Stufen. Gemessen: **16 Stimmen bei 3,2 % eines Desktop-Kerns** — die Reserve,
die ein Telefon braucht.

## Nachweise statt Behauptungen

Ein Synthesizer lässt sich nicht durch Hinsehen prüfen. `tools/test_dsp.cpp`
misst:

```
Attack 5 ms      -> gemessen 5,0 ms        Hüllkurvenzeiten stimmen
Release 500 ms   -> gemessen 489,5 ms
Sägezahn @2093Hz -> -41,6 dB Aliasing      Antialiasing wirkt
Cutoff-Sweep bei Resonanz 1,0 -> stabil    Filter explodiert nicht
24 Noten auf 16 Stimmen -> Limit gehalten  Voice-Stealing greift
16 Stimmen -> 31x Echtzeit                 genug Reserve fürs iPhone
```

`tools/verify_wasm.mjs` rendert dieselbe Notenfolge einmal nativ und einmal in
WebAssembly und vergleicht Sample für Sample:

```
Frames verglichen  : 288128
größte Abweichung  : 0.000e+0
ERGEBNIS: WASM und nativer Build sind bitgenau identisch.
```

Das ist der Grund, warum „ein Kern, zwei Plattformen" hier keine Absichts-
erklärung ist: was im Browser klingt, klingt auf dem iPhone genauso.

## Bauen und starten

Voraussetzungen: `clang` (mit wasm32-Ziel), `python3`, `node` — alles, was in
den meisten Entwicklungsumgebungen ohnehin liegt. **Emscripten wird nicht
gebraucht.**

```bash
# Parameterlisten für Web und iOS erzeugen
python3 tools/gen_params.py

# WebAssembly bauen (Ergebnis: synth/synth.wasm, rund 20 KB)
./synth/build_wasm.sh

# Tests
g++ -std=c++17 -O2 -ffp-contract=off -o /tmp/test_dsp tools/test_dsp.cpp dsp/SynthApi.cpp && /tmp/test_dsp

# Gleichheit von WASM und nativem Build prüfen
g++ -std=c++17 -O2 -ffp-contract=off -o /tmp/render tools/render_wav.cpp dsp/SynthApi.cpp
/tmp/render /tmp/out.wav --raw /tmp/native.f32
node tools/verify_wasm.mjs /tmp/native.f32

# Weboberfläche lokal (ES-Module brauchen HTTP, `file://` reicht nicht)
python3 -m http.server 8000     # dann http://localhost:8000/synth/
```

Auf GitHub Pages liegt die Weboberfläche unter `…/WebMTest/synth/`.

## Spielen

Tasten `A`–`L` und `W`,`E`,`T`,`Y`,`U` spielen, `Z`/`X` wechselt die Oktave.
Regler zieht man senkrecht, Doppelklick setzt auf den Standardwert zurück,
`Shift` verfeinert. Angeschlossene MIDI-Tastaturen werden erkannt (Web MIDI,
in Safari nicht verfügbar). Die Klaviatur ist mehrfingerfähig.

## Stand

**Fertig und geprüft:** DSP-Kern, WebAssembly-Build, Weboberfläche. Im Browser
getestet (Chromium): Audio startet, Noten klingen, keine Konsolenfehler.

**Geschrieben, aber hier nicht kompilierbar:** die iOS-App. Diese Umgebung
läuft auf Linux ohne Xcode — der Swift-Code ist vollständig, aber ungetestet.
Was dort noch zu tun ist, steht in [`ios/README.md`](ios/README.md).

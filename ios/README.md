# iOS-App

Bindet denselben C++-Kern nativ über CoreAudio ein. Ziel ist eine
Puffergröße von 128 Samples (~2,7 ms) — spürbar anders als im Browser.

## Ehrliche Vorbemerkung

Dieser Swift-Code wurde auf einem Linux-Rechner ohne Xcode geschrieben und
**nie kompiliert**. Der C++-Kern darunter ist getestet und läuft; der
Swift-Anteil ist sorgfältig geschrieben, aber beim ersten Bauen sind
Tippfehler und kleine API-Abweichungen zu erwarten. Plane die erste Sitzung
am Mac als Aufräumsitzung ein, nicht als Knopfdruck.

## Projekt erzeugen

```bash
brew install xcodegen
cd ios
xcodegen generate
open Synth.xcodeproj
```

Ohne XcodeGen, von Hand in Xcode:

1. Neues Projekt → iOS → App, SwiftUI, Name `Synth`.
2. Alle Dateien aus `ios/Synth/` hinzufügen (als Referenz, nicht kopieren).
3. `dsp/SynthApi.cpp` hinzufügen; die `.h`-Dateien nur in den Suchpfad legen.
4. Build Settings → *Objective-C Bridging Header* = `Synth/SynthBridge.h`.
5. Build Settings → *Header Search Paths* = `$(SRCROOT)/../dsp`.
6. Build Settings → *Other C++ Flags* = `-ffp-contract=off`
   (sonst rechnet ARM minimal anders als die Webversion).

## Woran die Latenz hängt

`AudioEngine.swift` fordert 128 Frames an. Das System darf ablehnen — deshalb
liest die App den tatsächlich gewährten Wert aus und zeigt ihn an, statt ihn zu
behaupten. Erwartungswerte:

| Gerät | typische Gesamtlatenz |
|---|---|
| iPhone, kabelgebundene Kopfhörer | 5–12 ms |
| iPhone, eingebauter Lautsprecher | 10–20 ms |
| AirPods / Bluetooth | 120–200 ms — technisch nicht zu beheben |

Bluetooth ist der eine Fall, in dem kein Code hilft. Wer die App ernsthaft
spielen will, braucht Kabel.

## Vor dem App Store

- [ ] **App-Icon in 1024×1024.** Die vorhandene `logo.jpg` ist 487×487 und
      damit zu klein. Ohne passendes Icon nimmt App Store Connect den Upload
      nicht an.
- [ ] Apple Developer Program (99 $/Jahr), Bundle-ID `com.daxfoxe.synth`
      registrieren.
- [ ] Auf einem echten Gerät testen. Der Simulator hat eine völlig andere
      Audiolatenz und sagt darüber nichts aus.
- [ ] Datenschutzerklärung — auch wenn die App nichts erhebt, verlangt App
      Store Connect eine URL und die Angabe „keine Daten erfasst".
- [ ] Screenshots für 6,7" und 6,5".
- [ ] Unterbrechungen prüfen: Anruf während des Spielens, App in den
      Hintergrund und zurück. `AudioEngine.swift` behandelt beides, aber das
      gehört auf echter Hardware nachgestellt — stumme Apps nach einem Anruf
      sind ein häufiger Ablehnungsgrund.

## Später

Als AUv3-Erweiterung ließe sich der Synth in GarageBand, Logic und AUM laden.
Der Kern ist dafür bereits geeignet (feste Puffer, keine Allokation,
`synth_process` ist zustandslos gegenüber dem Host). Es käme ein zweites Target
mit `AUAudioUnit`-Hülle hinzu — die Klangerzeugung bliebe unverändert.

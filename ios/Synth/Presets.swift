// Presets.swift - dieselben Startpunkte wie synth/presets.js.
// Bewusst als schlichte Tabelle: so laesst sich ein Patch zwischen Web und
// App per Copy-Paste abgleichen.

import Foundation

struct Preset: Identifiable, Hashable {
    let name: String
    let values: [String: Float]
    var id: String { name }
}

enum Presets {
    static let all: [Preset] = [
        Preset(name: "Bass", values: [
            "osc1Wave": 0, "osc1Level": 0.9, "osc2Wave": 1, "osc2Level": 0.35, "osc2Fine": -6,
            "subLevel": 0.55, "cutoff": 260, "resonance": 0.42, "filterDrive": 0.35,
            "filterEnv": 0.5, "filterKey": 0.25,
            "fAttack": 0.002, "fDecay": 0.16, "fSustain": 0.05, "fRelease": 0.12,
            "aAttack": 0.002, "aDecay": 0.5, "aSustain": 0.6, "aRelease": 0.12,
            "monoMode": 1, "glide": 0.04, "spread": 0, "delayMix": 0.06,
            "masterDrive": 0.25, "volume": 0.75,
        ]),
        Preset(name: "Lead", values: [
            "osc1Wave": 0, "osc1Level": 0.75, "osc2Wave": 0, "osc2Level": 0.7, "osc2Fine": 12,
            "subLevel": 0.2, "cutoff": 2400, "resonance": 0.3, "filterDrive": 0.3,
            "filterEnv": 0.3, "filterKey": 0.5,
            "fAttack": 0.01, "fDecay": 0.4, "fSustain": 0.4, "fRelease": 0.3,
            "aAttack": 0.01, "aDecay": 0.6, "aSustain": 0.8, "aRelease": 0.25,
            "lfoRate": 5.5, "lfoPitch": 0.25, "monoMode": 2, "glide": 0.06,
            "delayTime": 0.24, "delayFeedback": 0.3, "delayMix": 0.26, "volume": 0.65,
        ]),
        Preset(name: "Pad", values: [
            "osc1Wave": 0, "osc1Level": 0.6, "osc2Wave": 2, "osc2Level": 0.55, "osc2Fine": -9,
            "subLevel": 0.25, "noiseLevel": 0.04, "cutoff": 900, "resonance": 0.22,
            "filterEnv": 0.35, "filterKey": 0.4,
            "fAttack": 0.9, "fDecay": 2.0, "fSustain": 0.45, "fRelease": 1.6,
            "aAttack": 0.7, "aDecay": 1.5, "aSustain": 0.85, "aRelease": 1.5,
            "lfoRate": 0.35, "lfoCutoff": 0.18, "spread": 0.7,
            "delayTime": 0.44, "delayFeedback": 0.42, "delayMix": 0.34, "volume": 0.6,
        ]),
        Preset(name: "Pluck", values: [
            "osc1Wave": 1, "osc1Pw": 0.32, "osc1Level": 0.8, "osc2Wave": 0, "osc2Level": 0.4,
            "osc2Fine": 5, "subLevel": 0.15, "cutoff": 1500, "resonance": 0.55,
            "filterDrive": 0.2, "filterEnv": 0.6, "filterKey": 0.45,
            "fAttack": 0.001, "fDecay": 0.18, "fSustain": 0.0, "fRelease": 0.15,
            "aAttack": 0.001, "aDecay": 0.35, "aSustain": 0.0, "aRelease": 0.18,
            "spread": 0.5, "delayTime": 0.19, "delayFeedback": 0.36, "delayMix": 0.28,
            "volume": 0.7,
        ]),
        Preset(name: "Sweep", values: [
            "osc1Wave": 0, "osc1Level": 0.8, "osc2Wave": 1, "osc2Level": 0.6, "osc2Fine": -14,
            "subLevel": 0.3, "noiseLevel": 0.08, "cutoff": 180, "resonance": 0.78,
            "filterDrive": 0.45, "filterEnv": 0.8, "filterKey": 0.2,
            "fAttack": 1.8, "fDecay": 3.0, "fSustain": 0.7, "fRelease": 2.0,
            "aAttack": 0.3, "aDecay": 2.0, "aSustain": 0.9, "aRelease": 1.0,
            "lfoRate": 0.18, "lfoCutoff": 0.3, "spread": 0.6,
            "delayFeedback": 0.5, "delayMix": 0.3, "masterDrive": 0.3, "volume": 0.6,
        ]),
        Preset(name: "Drone", values: [
            "osc1Wave": 2, "osc1Level": 0.7, "osc2Wave": 0, "osc2Level": 0.5,
            "osc2Octave": -1, "osc2Fine": 4, "subLevel": 0.6, "cutoff": 420,
            "resonance": 0.6, "filterDrive": 0.5, "filterEnv": 0.1,
            "fAttack": 2.5, "fDecay": 4.0, "fSustain": 0.8, "fRelease": 3.0,
            "aAttack": 1.5, "aDecay": 3.0, "aSustain": 1.0, "aRelease": 2.5,
            "lfoRate": 0.08, "lfoPitch": 0.15, "lfoCutoff": 0.25, "spread": 0.85,
            "delayTime": 0.75, "delayFeedback": 0.55, "delayMix": 0.4,
            "masterDrive": 0.35, "volume": 0.55,
        ]),
    ]
}

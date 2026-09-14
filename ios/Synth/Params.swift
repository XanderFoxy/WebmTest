// AUTOMATISCH ERZEUGT aus dsp/Params.def - nicht von Hand aendern.
// Neu erzeugen mit: python3 tools/gen_params.py

import Foundation

enum ParamCurve { case linear, exponential, stepped }

struct ParamInfo: Identifiable, Hashable {
    let id: Int32
    let key: String
    let label: String
    let group: String
    let min: Float
    let max: Float
    let def: Float
    let curve: ParamCurve
    let unit: String?
    let choices: [String]?

    /// Reglerstellung 0...1 -> echter Wert. Gleiche Kurven wie in
    /// dsp/Params.h und synth/app.js, damit ein Patch ueberall gleich klingt.
    func fromNorm(_ n: Float) -> Float {
        let c = Swift.min(1, Swift.max(0, n))
        switch curve {
        case .exponential: return min * powf(max / min, c)
        case .stepped:     return (min + c * (max - min)).rounded()
        case .linear:      return min + c * (max - min)
        }
    }

    func toNorm(_ v: Float) -> Float {
        let c = Swift.min(max, Swift.max(min, v))
        if curve == .exponential { return logf(c / min) / logf(max / min) }
        return (c - min) / (max - min)
    }
}

enum Params {
    static let all: [ParamInfo] = [
        ParamInfo(id: 0, key: "osc1Wave", label: "Welle", group: "Oszillator 1", min: 0, max: 3, def: 0, curve: .stepped, unit: nil, choices: ["Saege", "Rechteck", "Dreieck", "Sinus"]),
        ParamInfo(id: 1, key: "osc1Octave", label: "Oktave", group: "Oszillator 1", min: -2, max: 2, def: 0, curve: .stepped, unit: nil, choices: nil),
        ParamInfo(id: 2, key: "osc1Semi", label: "Halbton", group: "Oszillator 1", min: -12, max: 12, def: 0, curve: .stepped, unit: "HT", choices: nil),
        ParamInfo(id: 3, key: "osc1Fine", label: "Fein", group: "Oszillator 1", min: -50, max: 50, def: 0, curve: .linear, unit: "ct", choices: nil),
        ParamInfo(id: 4, key: "osc1Pw", label: "Pulsbreite", group: "Oszillator 1", min: 0.05, max: 0.95, def: 0.5, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 5, key: "osc1Level", label: "Pegel", group: "Oszillator 1", min: 0, max: 1, def: 0.8, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 6, key: "osc2Wave", label: "Welle", group: "Oszillator 2", min: 0, max: 3, def: 1, curve: .stepped, unit: nil, choices: ["Saege", "Rechteck", "Dreieck", "Sinus"]),
        ParamInfo(id: 7, key: "osc2Octave", label: "Oktave", group: "Oszillator 2", min: -2, max: 2, def: 0, curve: .stepped, unit: nil, choices: nil),
        ParamInfo(id: 8, key: "osc2Semi", label: "Halbton", group: "Oszillator 2", min: -12, max: 12, def: 0, curve: .stepped, unit: "HT", choices: nil),
        ParamInfo(id: 9, key: "osc2Fine", label: "Fein", group: "Oszillator 2", min: -50, max: 50, def: 7, curve: .linear, unit: "ct", choices: nil),
        ParamInfo(id: 10, key: "osc2Pw", label: "Pulsbreite", group: "Oszillator 2", min: 0.05, max: 0.95, def: 0.5, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 11, key: "osc2Level", label: "Pegel", group: "Oszillator 2", min: 0, max: 1, def: 0.5, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 12, key: "subLevel", label: "Sub", group: "Mixer", min: 0, max: 1, def: 0.3, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 13, key: "noiseLevel", label: "Rauschen", group: "Mixer", min: 0, max: 1, def: 0, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 14, key: "cutoff", label: "Cutoff", group: "Filter", min: 20, max: 20000, def: 1200, curve: .exponential, unit: "Hz", choices: nil),
        ParamInfo(id: 15, key: "resonance", label: "Resonanz", group: "Filter", min: 0, max: 1, def: 0.35, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 16, key: "filterDrive", label: "Drive", group: "Filter", min: 0, max: 1, def: 0.2, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 17, key: "filterEnv", label: "Env-Menge", group: "Filter", min: -1, max: 1, def: 0.45, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 18, key: "filterKey", label: "Key-Track", group: "Filter", min: 0, max: 1, def: 0.3, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 19, key: "fAttack", label: "Attack", group: "Filter-Huellkurve", min: 0.001, max: 10, def: 0.005, curve: .exponential, unit: "s", choices: nil),
        ParamInfo(id: 20, key: "fDecay", label: "Decay", group: "Filter-Huellkurve", min: 0.001, max: 10, def: 0.35, curve: .exponential, unit: "s", choices: nil),
        ParamInfo(id: 21, key: "fSustain", label: "Sustain", group: "Filter-Huellkurve", min: 0, max: 1, def: 0.15, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 22, key: "fRelease", label: "Release", group: "Filter-Huellkurve", min: 0.001, max: 10, def: 0.3, curve: .exponential, unit: "s", choices: nil),
        ParamInfo(id: 23, key: "aAttack", label: "Attack", group: "Amp-Huellkurve", min: 0.001, max: 10, def: 0.004, curve: .exponential, unit: "s", choices: nil),
        ParamInfo(id: 24, key: "aDecay", label: "Decay", group: "Amp-Huellkurve", min: 0.001, max: 10, def: 0.6, curve: .exponential, unit: "s", choices: nil),
        ParamInfo(id: 25, key: "aSustain", label: "Sustain", group: "Amp-Huellkurve", min: 0, max: 1, def: 0.7, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 26, key: "aRelease", label: "Release", group: "Amp-Huellkurve", min: 0.001, max: 10, def: 0.25, curve: .exponential, unit: "s", choices: nil),
        ParamInfo(id: 27, key: "lfoWave", label: "Welle", group: "LFO", min: 0, max: 3, def: 0, curve: .stepped, unit: nil, choices: ["Sinus", "Dreieck", "Rechteck", "S&H"]),
        ParamInfo(id: 28, key: "lfoRate", label: "Rate", group: "LFO", min: 0.01, max: 30, def: 5, curve: .exponential, unit: "Hz", choices: nil),
        ParamInfo(id: 29, key: "lfoPitch", label: "-> Tonhoehe", group: "LFO", min: 0, max: 12, def: 0, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 30, key: "lfoCutoff", label: "-> Cutoff", group: "LFO", min: 0, max: 1, def: 0, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 31, key: "lfoPw", label: "-> Pulsbr.", group: "LFO", min: 0, max: 1, def: 0, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 32, key: "glide", label: "Glide", group: "Spiel", min: 0, max: 2, def: 0, curve: .linear, unit: "s", choices: nil),
        ParamInfo(id: 33, key: "monoMode", label: "Modus", group: "Spiel", min: 0, max: 2, def: 0, curve: .stepped, unit: nil, choices: ["Poly", "Mono", "Legato"]),
        ParamInfo(id: 34, key: "bendRange", label: "Bend", group: "Spiel", min: 0, max: 24, def: 2, curve: .stepped, unit: "HT", choices: nil),
        ParamInfo(id: 35, key: "velAmount", label: "Velocity", group: "Spiel", min: 0, max: 1, def: 0.6, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 36, key: "spread", label: "Stereo", group: "Spiel", min: 0, max: 1, def: 0.35, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 37, key: "delayTime", label: "Zeit", group: "Delay", min: 0.02, max: 2, def: 0.28, curve: .exponential, unit: "s", choices: nil),
        ParamInfo(id: 38, key: "delayFeedback", label: "Feedback", group: "Delay", min: 0, max: 0.95, def: 0.32, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 39, key: "delayMix", label: "Mix", group: "Delay", min: 0, max: 1, def: 0.2, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 40, key: "masterDrive", label: "Drive", group: "Master", min: 0, max: 1, def: 0.15, curve: .linear, unit: nil, choices: nil),
        ParamInfo(id: 41, key: "volume", label: "Lautstaerke", group: "Master", min: 0, max: 1, def: 0.7, curve: .linear, unit: nil, choices: nil),
    ]

    static let byKey: [String: ParamInfo] =
        Dictionary(uniqueKeysWithValues: all.map { ($0.key, $0) })

    static let groups: [String] = {
        var seen = Set<String>()
        return all.compactMap { seen.insert($0.group).inserted ? $0.group : nil }
    }()

    static func inGroup(_ group: String) -> [ParamInfo] {
        all.filter { $0.group == group }
    }
}

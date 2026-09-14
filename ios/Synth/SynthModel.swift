// SynthModel.swift - Bindeglied zwischen Oberflaeche und Audio-Engine.

import SwiftUI
import Combine

@MainActor
final class SynthModel: ObservableObject {
    let audio = AudioEngine()

    @Published var values: [String: Float] = [:]
    @Published var heldNotes: Set<Int> = []
    @Published var octave: Int = 0
    @Published var isRunning = false
    @Published var peak: Float = 0
    @Published var voiceCount: Int = 0
    @Published var latencyText: String = "--"
    @Published var startError: String?

    private var meterTimer: AnyCancellable?

    init() {
        for p in Params.all { values[p.key] = p.def }
    }

    func start() {
        do {
            try audio.start()
            isRunning = true
            latencyText = String(format: "%.1f ms", audio.outputLatencyMs)
            for p in Params.all { audio.setParam(p.id, values[p.key] ?? p.def) }

            // Pegelanzeige im UI-Takt, nicht im Audiotakt.
            meterTimer = Timer.publish(every: 1.0 / 20.0, on: .main, in: .common)
                .autoconnect()
                .sink { [weak self] _ in
                    guard let self else { return }
                    self.peak = self.audio.peakLevel
                    self.voiceCount = self.audio.activeVoices
                }
        } catch {
            startError = error.localizedDescription
        }
    }

    func setValue(_ key: String, _ value: Float) {
        guard let p = Params.byKey[key] else { return }
        let clamped = Swift.min(p.max, Swift.max(p.min, value))
        values[key] = clamped
        audio.setParam(p.id, clamped)
    }

    func value(_ key: String) -> Float { values[key] ?? Params.byKey[key]?.def ?? 0 }

    func noteOn(_ note: Int, velocity: Float = 0.85) {
        guard !heldNotes.contains(note) else { return }
        heldNotes.insert(note)
        audio.noteOn(note, velocity: velocity)
    }

    func noteOff(_ note: Int) {
        guard heldNotes.remove(note) != nil else { return }
        audio.noteOff(note)
    }

    func panic() {
        heldNotes.removeAll()
        audio.panic()
    }

    func apply(preset: Preset) {
        for p in Params.all {
            setValue(p.key, preset.values[p.key] ?? p.def)
        }
    }

    func formatted(_ p: ParamInfo) -> String {
        let v = value(p.key)
        if let choices = p.choices {
            let index = Int(v.rounded())
            return choices.indices.contains(index) ? choices[index] : "\(index)"
        }
        switch p.unit {
        case "s":  return v < 1 ? "\(Int((v * 1000).rounded())) ms" : String(format: "%.2f s", v)
        case "Hz": return v >= 1000 ? String(format: "%.2f k", v / 1000)
                                    : String(format: v < 10 ? "%.2f" : "%.0f", v)
        case "ct", "HT": return String(format: "%+.0f", v)
        default:
            return p.curve == .stepped ? String(format: "%+.0f", v) : String(format: "%.2f", v)
        }
    }
}

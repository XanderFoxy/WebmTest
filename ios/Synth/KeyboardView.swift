// KeyboardView.swift - mehrfingerfaehige Klaviatur.
//
// SwiftUI liefert keine echten Multitouch-Ereignisse fuer mehrere gleichzeitige
// Gesten, deshalb sitzt darunter eine UIView, die touchesBegan/Moved/Ended
// direkt auswertet. Nur so lassen sich Akkorde greifen und Glissandi spielen.

import SwiftUI
import UIKit

struct KeyboardView: UIViewRepresentable {
    @ObservedObject var model: SynthModel
    var lowNote: Int
    var octaves: Int

    func makeUIView(context: Context) -> PianoView {
        let view = PianoView()
        view.onNoteOn = { note, velocity in model.noteOn(note, velocity: velocity) }
        view.onNoteOff = { note in model.noteOff(note) }
        view.configure(lowNote: lowNote, octaves: octaves)
        return view
    }

    func updateUIView(_ view: PianoView, context: Context) {
        view.configure(lowNote: lowNote, octaves: octaves)
        view.setHeld(model.heldNotes)
    }
}

final class PianoView: UIView {
    var onNoteOn: ((Int, Float) -> Void)?
    var onNoteOff: ((Int) -> Void)?

    private static let whiteOffsets = [0, 2, 4, 5, 7, 9, 11]
    private static let blackOffsets: [(semi: Int, afterWhite: Int)] =
        [(1, 0), (3, 1), (6, 3), (8, 4), (10, 5)]

    private var lowNote = 48
    private var octaves = 2
    private var keyLayers: [Int: CALayer] = [:]
    private var held: Set<Int> = []
    private var touchNotes: [UITouch: Int] = [:]

    override init(frame: CGRect) {
        super.init(frame: frame)
        isMultipleTouchEnabled = true
        backgroundColor = .black
    }

    required init?(coder: NSCoder) { fatalError("init(coder:) wird nicht benutzt") }

    func configure(lowNote: Int, octaves: Int) {
        guard lowNote != self.lowNote || octaves != self.octaves || keyLayers.isEmpty else { return }
        self.lowNote = lowNote
        self.octaves = octaves
        setNeedsLayout()
    }

    func setHeld(_ notes: Set<Int>) {
        guard notes != held else { return }
        held = notes
        for (note, layer) in keyLayers {
            layer.backgroundColor = color(for: note).cgColor
        }
    }

    private func isBlack(_ note: Int) -> Bool {
        [1, 3, 6, 8, 10].contains(((note % 12) + 12) % 12)
    }

    private func color(for note: Int) -> UIColor {
        if held.contains(note) { return UIColor(red: 0.753, green: 0.153, blue: 0.106, alpha: 1) }
        return isBlack(note) ? UIColor(white: 0.06, alpha: 1) : UIColor(white: 0.95, alpha: 1)
    }

    override func layoutSubviews() {
        super.layoutSubviews()
        layer.sublayers?.forEach { $0.removeFromSuperlayer() }
        keyLayers.removeAll()

        let whiteCount = CGFloat(octaves * 7)
        guard whiteCount > 0, bounds.width > 0 else { return }
        let whiteWidth = bounds.width / whiteCount

        for o in 0..<octaves {
            for (i, semi) in Self.whiteOffsets.enumerated() {
                let note = lowNote + o * 12 + semi
                let l = CALayer()
                l.frame = CGRect(x: CGFloat(o * 7 + i) * whiteWidth, y: 0,
                                 width: whiteWidth - 1, height: bounds.height)
                l.backgroundColor = color(for: note).cgColor
                layer.addSublayer(l)
                keyLayers[note] = l
            }
        }
        for o in 0..<octaves {
            for entry in Self.blackOffsets {
                let note = lowNote + o * 12 + entry.semi
                let w = whiteWidth * 0.62
                let l = CALayer()
                l.frame = CGRect(x: CGFloat(o * 7 + entry.afterWhite + 1) * whiteWidth - w / 2,
                                 y: 0, width: w, height: bounds.height * 0.62)
                l.backgroundColor = color(for: note).cgColor
                l.zPosition = 1
                layer.addSublayer(l)
                keyLayers[note] = l
            }
        }
    }

    // Schwarze Tasten liegen oben und werden deshalb zuerst geprueft.
    private func note(at point: CGPoint) -> Int? {
        for (note, layer) in keyLayers where isBlack(note) && layer.frame.contains(point) { return note }
        for (note, layer) in keyLayers where !isBlack(note) && layer.frame.contains(point) { return note }
        return nil
    }

    override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent?) {
        for touch in touches {
            guard let note = note(at: touch.location(in: self)) else { continue }
            touchNotes[touch] = note
            // Anschlagstaerke aus der vertikalen Trefferposition: unten = fester.
            let rel = Float(touch.location(in: self).y / max(bounds.height, 1))
            onNoteOn?(note, min(1, 0.45 + rel * 0.6))
        }
    }

    override func touchesMoved(_ touches: Set<UITouch>, with event: UIEvent?) {
        for touch in touches {
            guard let current = touchNotes[touch],
                  let note = note(at: touch.location(in: self)), note != current else { continue }
            onNoteOff?(current)          // Glissando
            touchNotes[touch] = note
            onNoteOn?(note, 0.85)
        }
    }

    override func touchesEnded(_ touches: Set<UITouch>, with event: UIEvent?) { release(touches) }
    override func touchesCancelled(_ touches: Set<UITouch>, with event: UIEvent?) { release(touches) }

    private func release(_ touches: Set<UITouch>) {
        for touch in touches {
            if let note = touchNotes.removeValue(forKey: touch) { onNoteOff?(note) }
        }
    }
}

// KnobView.swift - Drehregler. Vertikales Ziehen, Doppeltippen setzt zurueck.
import SwiftUI

struct KnobView: View {
    let info: ParamInfo
    let value: Float
    let display: String
    let onChange: (Float) -> Void

    private let arcStart = -135.0
    private let arcSweep = 270.0
    private let size: CGFloat = 46

    /// Bipolare Parameter fuellen ab der Mitte statt ab links.
    private var isBipolar: Bool { info.min < 0 && info.max > 0 && abs(info.min + info.max) < 1e-6 }

    @State private var dragStart: Float?

    var body: some View {
        VStack(spacing: 4) {
            ZStack {
                ring(from: arcStart, to: arcStart + arcSweep, color: Theme.lineStrong)
                ring(from: fillStart, to: angle, color: isBipolar ? Theme.fg : Theme.accent)
                pointer
            }
            .frame(width: size, height: size)
            .contentShape(Rectangle())
            .gesture(drag)
            .onTapGesture(count: 2) { onChange(info.def) }

            Text(info.label).moduleLabel(8).multilineTextAlignment(.center)
            Text(display)
                .font(.system(size: 10, weight: .regular).monospacedDigit())
                .foregroundStyle(Theme.fg)
        }
        .accessibilityElement()
        .accessibilityLabel("\(info.group) \(info.label)")
        .accessibilityValue(display)
        .accessibilityAdjustableAction { direction in
            let step: Float = direction == .increment ? 0.02 : -0.02
            onChange(info.fromNorm(info.toNorm(value) + step))
        }
    }

    private var norm: Double { Double(info.toNorm(value)) }
    private var angle: Double { arcStart + norm * arcSweep }
    private var fillStart: Double { isBipolar ? arcStart + arcSweep / 2 : arcStart }

    private func ring(from: Double, to: Double, color: Color) -> some View {
        Circle()
            .trim(from: min(from, to).normalizedTurn, to: max(from, to).normalizedTurn)
            .stroke(color, style: StrokeStyle(lineWidth: 3, lineCap: .butt))
            .rotationEffect(.degrees(90))   // Trim beginnt bei 3 Uhr
            .padding(4)
    }

    private var pointer: some View {
        Rectangle()
            .fill(Theme.fg)
            .frame(width: 2, height: size / 2 - 5)
            .offset(y: -(size / 4) - 1)
            .rotationEffect(.degrees(angle))
    }

    private var drag: some Gesture {
        DragGesture(minimumDistance: 0)
            .onChanged { g in
                if dragStart == nil { dragStart = info.toNorm(value) }
                // 200 Punkte fuer den vollen Weg - gleiche Empfindlichkeit wie im Web.
                let delta = Float(-g.translation.height / 200)
                onChange(info.fromNorm((dragStart ?? 0) + delta))
            }
            .onEnded { _ in dragStart = nil }
    }
}

private extension Double {
    /// Grad (-135 ... +135) -> Anteil eines vollen Kreises fuer Circle().trim
    var normalizedTurn: CGFloat { CGFloat((self + 135) / 360 + 0.375).truncatingRemainder(dividingBy: 1) }
}

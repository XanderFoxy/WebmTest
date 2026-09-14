// Theme.swift - dieselben Farben und Proportionen wie synth/style.css.
import SwiftUI

enum Theme {
    static let bg      = Color.black
    static let panel   = Color(white: 0.043)
    static let line    = Color(white: 0.14)
    static let lineStrong = Color(white: 0.23)
    static let fg      = Color.white
    static let muted   = Color(white: 0.48)
    static let accent  = Color(red: 0.753, green: 0.153, blue: 0.106)  // #C0271B

    static func label(_ size: CGFloat = 8) -> Font {
        .system(size: size, weight: .bold, design: .default)
    }
}

extension View {
    /// Versalien mit weiter Laufweite - das Schriftbild des Logos.
    func moduleLabel(_ size: CGFloat = 9, color: Color = Theme.muted) -> some View {
        self.font(Theme.label(size))
            .textCase(.uppercase)
            .tracking(size * 0.22)
            .foregroundStyle(color)
    }
}

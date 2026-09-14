// ContentView.swift - Hauptoberflaeche, gleicher Aufbau wie die Webversion.
import SwiftUI

struct ContentView: View {
    @StateObject private var model = SynthModel()
    @State private var selectedPreset: String?

    var body: some View {
        ZStack {
            Theme.bg.ignoresSafeArea()

            VStack(spacing: 0) {
                header
                Divider().background(Theme.line)

                ScrollView {
                    LazyVStack(spacing: 12) {
                        presetModule
                        ForEach(Params.groups, id: \.self) { group in
                            moduleView(group: group)
                        }
                    }
                    .padding(12)
                }

                keyboardBar
            }

            if !model.isRunning { startGate }
        }
        .preferredColorScheme(.dark)
        .statusBarHidden(false)
    }

    // MARK: - Kopfzeile

    private var header: some View {
        HStack(spacing: 12) {
            Image("Logo")
                .resizable().scaledToFit()
                .frame(width: 36, height: 36)

            VStack(alignment: .leading, spacing: 2) {
                Text("Synth").font(.system(size: 14, weight: .heavy)).tracking(3)
                    .foregroundStyle(Theme.fg)
                Text("C++ / CoreAudio").moduleLabel(9)
            }
            Spacer()

            readout("Latenz", model.latencyText)
            readout("Stimmen", String(format: "%02d", model.voiceCount))

            // Pegelanzeige
            GeometryReader { geo in
                ZStack(alignment: .bottom) {
                    Rectangle().fill(Theme.line)
                    Rectangle().fill(Theme.accent)
                        .frame(height: geo.size.height * CGFloat(min(1, model.peak)))
                }
            }
            .frame(width: 4, height: 32)
        }
        .padding(.horizontal, 14)
        .padding(.vertical, 10)
    }

    private func readout(_ title: String, _ value: String) -> some View {
        VStack(alignment: .leading, spacing: 1) {
            Text(title).moduleLabel(8)
            Text(value)
                .font(.system(size: 12, weight: .semibold).monospacedDigit())
                .foregroundStyle(Theme.fg)
        }
    }

    // MARK: - Module

    private func moduleView(group: String) -> some View {
        let params = Params.inGroup(group)
        return VStack(alignment: .leading, spacing: 12) {
            HStack(spacing: 8) {
                Text(group).moduleLabel(9)
                Rectangle().fill(Theme.line).frame(height: 1)
            }

            ForEach(params.filter { $0.choices != nil }) { p in
                choiceRow(p)
            }

            let knobs = params.filter { $0.choices == nil }
            if !knobs.isEmpty {
                LazyVGrid(columns: [GridItem(.adaptive(minimum: 66), spacing: 6)], spacing: 10) {
                    ForEach(knobs) { p in
                        KnobView(info: p, value: model.value(p.key), display: model.formatted(p)) {
                            model.setValue(p.key, $0)
                        }
                    }
                }
            }
        }
        .padding(12)
        .frame(maxWidth: .infinity, alignment: .leading)
        .background(Theme.panel)
        .overlay(Rectangle().stroke(Theme.line, lineWidth: 1))
    }

    private func choiceRow(_ p: ParamInfo) -> some View {
        VStack(alignment: .leading, spacing: 5) {
            Text(p.label).moduleLabel(8)
            HStack(spacing: 4) {
                ForEach(Array((p.choices ?? []).enumerated()), id: \.offset) { index, name in
                    let active = Int(model.value(p.key).rounded()) == index
                    Button { model.setValue(p.key, Float(index)) } label: {
                        Text(name)
                            .font(.system(size: 9, weight: .bold))
                            .tracking(0.8)
                            .frame(maxWidth: .infinity)
                            .padding(.vertical, 7)
                            .background(active ? Theme.fg : Color.clear)
                            .foregroundStyle(active ? Color.black : Theme.fg)
                            .overlay(Rectangle().stroke(active ? Theme.fg : Theme.line, lineWidth: 1))
                    }
                    .buttonStyle(.plain)
                }
            }
        }
    }

    private var presetModule: some View {
        VStack(alignment: .leading, spacing: 12) {
            HStack(spacing: 8) {
                Text("Presets").moduleLabel(9)
                Rectangle().fill(Theme.line).frame(height: 1)
            }
            LazyVGrid(columns: [GridItem(.adaptive(minimum: 100), spacing: 6)], spacing: 6) {
                ForEach(Presets.all) { preset in
                    let active = selectedPreset == preset.name
                    Button {
                        model.apply(preset: preset)
                        selectedPreset = preset.name
                    } label: {
                        Text(preset.name)
                            .font(.system(size: 10, weight: .bold)).tracking(1.4)
                            .textCase(.uppercase)
                            .frame(maxWidth: .infinity)
                            .padding(.vertical, 9)
                            .background(active ? Theme.fg : Color.clear)
                            .foregroundStyle(active ? Color.black : Theme.fg)
                            .overlay(Rectangle().stroke(active ? Theme.fg : Theme.lineStrong, lineWidth: 1))
                    }
                    .buttonStyle(.plain)
                }
            }
        }
        .padding(12)
        .background(Theme.panel)
        .overlay(Rectangle().stroke(Theme.line, lineWidth: 1))
    }

    // MARK: - Klaviatur

    private var keyboardBar: some View {
        VStack(spacing: 8) {
            HStack(spacing: 8) {
                Text("3 Oktaven \u{00B7} mehrfingrig").moduleLabel(9)
                Spacer()
                barButton("\u{2212}") { model.octave = max(-3, model.octave - 1) }
                Text(model.octave >= 0 ? "+\(model.octave)" : "\(model.octave)")
                    .font(.system(size: 12, weight: .semibold).monospacedDigit())
                    .foregroundStyle(Theme.fg)
                barButton("+") { model.octave = min(3, model.octave + 1) }
                barButton("Panic") { model.panic() }
            }
            KeyboardView(model: model, lowNote: 48 + model.octave * 12, octaves: 3)
                .frame(height: 118)
        }
        .padding(.horizontal, 10)
        .padding(.top, 8)
        .padding(.bottom, 6)
        .background(Theme.bg)
        .overlay(Rectangle().fill(Theme.line).frame(height: 1), alignment: .top)
    }

    private func barButton(_ title: String, action: @escaping () -> Void) -> some View {
        Button(action: action) {
            Text(title)
                .font(.system(size: 10, weight: .bold)).tracking(1.2)
                .textCase(.uppercase)
                .padding(.horizontal, 12).padding(.vertical, 8)
                .overlay(Rectangle().stroke(Theme.lineStrong, lineWidth: 1))
                .foregroundStyle(Theme.fg)
        }
        .buttonStyle(.plain)
    }

    // MARK: - Startdialog

    private var startGate: some View {
        ZStack {
            Color.black.ignoresSafeArea()
            VStack(spacing: 24) {
                Image("Logo").resizable().scaledToFit().frame(width: 130, height: 130)
                Text("DaXFoXe Synth")
                    .font(.system(size: 13, weight: .heavy)).tracking(4)
                    .textCase(.uppercase).foregroundStyle(Theme.fg)
                Text("Subtraktiver Synthesizer mit nativem C++-Kern.")
                    .font(.system(size: 12)).foregroundStyle(Theme.muted)
                    .multilineTextAlignment(.center).frame(maxWidth: 300)

                Button { model.start() } label: {
                    Text("Starten")
                        .font(.system(size: 12, weight: .bold)).tracking(3)
                        .textCase(.uppercase)
                        .padding(.horizontal, 34).padding(.vertical, 14)
                        .background(Theme.accent)
                        .foregroundStyle(Theme.fg)
                }
                .buttonStyle(.plain)

                if let error = model.startError {
                    Text(error).font(.system(size: 11)).foregroundStyle(Theme.accent)
                        .multilineTextAlignment(.center)
                }
            }
            .padding(24)
        }
    }
}

#Preview {
    ContentView()
}

// AudioEngine.swift - CoreAudio-Anbindung des C++-Kerns.
//
// Hier entscheidet sich die Latenz. Drei Dinge zaehlen:
//
//   1. Puffergroesse. setPreferredIOBufferDuration verlangt 128 Frames
//      (~2,7 ms bei 48 kHz). Das System darf das ablehnen, deshalb wird der
//      tatsaechlich gewaehrte Wert ausgelesen und angezeigt statt geraten.
//   2. Kategorie .playback mit mode .default - keine Messketten, keine
//      Signalverarbeitung des Systems dazwischen.
//   3. Der Renderblock selbst. Er laeuft auf einem Thread mit harter
//      Deadline: keine Allokation, kein Swift-ARC auf neuen Objekten, kein
//      Lock, kein print. Er ruft ausschliesslich synth_process auf - und der
//      Kern haelt dieselbe Regel ein.
//
// Noten und Parameter kommen aus dem UI-Thread. Die C-Funktionen schreiben nur
// einzelne float/int-Felder; auf ARM sind solche Schreibvorgaenge atomar, und
// ein um einen Block verspaetet uebernommener Reglerwert ist hoerbar
// irrelevant. Deshalb braucht es hier keine Sperre - eine Sperre im
// Audiothread waere der eigentliche Fehler.

import AVFoundation

final class AudioEngine {
    private let engine = AVAudioEngine()
    private var sourceNode: AVAudioSourceNode?

    private(set) var sampleRate: Double = 48000
    private(set) var bufferFrames: Int = 0
    private(set) var isRunning = false

    /// Gesamte Ausgabelatenz in Millisekunden, wie vom System gemeldet.
    var outputLatencyMs: Double {
        let session = AVAudioSession.sharedInstance()
        return (session.outputLatency + session.ioBufferDuration) * 1000
    }

    func start() throws {
        let session = AVAudioSession.sharedInstance()
        try session.setCategory(.playback, mode: .default, options: [])
        try session.setPreferredSampleRate(48000)
        // 128 Frames: die kleinste Groesse, die iOS zuverlaessig bedient.
        try session.setPreferredIOBufferDuration(128.0 / 48000.0)
        try session.setActive(true)

        sampleRate = session.sampleRate
        bufferFrames = Int((session.ioBufferDuration * sampleRate).rounded())

        synth_init(Float(sampleRate), 16)

        let format = AVAudioFormat(standardFormatWithSampleRate: sampleRate, channels: 2)!

        // Der Renderblock. Alles darin ist echtzeitfaehig.
        let node = AVAudioSourceNode(format: format) { _, _, frameCount, audioBufferList in
            let buffers = UnsafeMutableAudioBufferListPointer(audioBufferList)
            guard buffers.count >= 2,
                  let left = buffers[0].mData?.assumingMemoryBound(to: Float.self),
                  let right = buffers[1].mData?.assumingMemoryBound(to: Float.self)
            else { return kAudioServicesUnsupportedPropertyError }

            synth_process(left, right, Int32(frameCount))
            return noErr
        }

        engine.attach(node)
        engine.connect(node, to: engine.mainMixerNode, format: format)
        engine.mainMixerNode.outputVolume = 1.0
        engine.prepare()
        try engine.start()

        sourceNode = node
        isRunning = true

        registerInterruptionHandling()
    }

    func stop() {
        engine.stop()
        isRunning = false
        try? AVAudioSession.sharedInstance().setActive(false)
    }

    // MARK: - Spiel und Parameter

    func noteOn(_ note: Int, velocity: Float)  { synth_note_on(Int32(note), velocity) }
    func noteOff(_ note: Int)                  { synth_note_off(Int32(note)) }
    func allNotesOff()                         { synth_all_notes_off() }
    func panic()                               { synth_panic() }
    func pitchBend(_ normalized: Float)        { synth_pitch_bend(normalized) }
    func setParam(_ id: Int32, _ value: Float) { synth_set_param(id, value) }
    func getParam(_ id: Int32) -> Float        { synth_get_param(id) }

    var activeVoices: Int { Int(synth_active_voices()) }
    var peakLevel: Float  { synth_peak_level() }

    // MARK: - Unterbrechungen

    // Ein Anruf oder ein anderer Ton haelt die Engine an. Ohne diese Behandlung
    // bleibt die App danach stumm - einer der haeufigsten Ablehnungsgruende
    // fuer Audio-Apps im Review.
    private func registerInterruptionHandling() {
        NotificationCenter.default.addObserver(
            forName: AVAudioSession.interruptionNotification,
            object: AVAudioSession.sharedInstance(),
            queue: .main
        ) { [weak self] notification in
            guard let self,
                  let raw = notification.userInfo?[AVAudioSessionInterruptionTypeKey] as? UInt,
                  let type = AVAudioSession.InterruptionType(rawValue: raw)
            else { return }

            switch type {
            case .began:
                self.panic()
            case .ended:
                try? AVAudioSession.sharedInstance().setActive(true)
                if !self.engine.isRunning { try? self.engine.start() }
            @unknown default:
                break
            }
        }

        NotificationCenter.default.addObserver(
            forName: AVAudioSession.mediaServicesWereResetNotification,
            object: nil, queue: .main
        ) { [weak self] _ in
            // Die Audiodienste wurden neu gestartet: alles neu aufbauen.
            self?.stop()
            try? self?.start()
        }
    }
}

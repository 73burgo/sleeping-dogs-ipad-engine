import AVFoundation
import Foundation

@_silgen_name("sdie_wwise_pck_find")
private func sdieWwisePckFind(_ header: UnsafePointer<UInt8>?, _ size: Int,
                              _ streamId: UInt32,
                              _ outOffset: UnsafeMutablePointer<UInt32>?,
                              _ outSize: UnsafeMutablePointer<UInt32>?) -> Int32

@_silgen_name("sdie_wwise_decode_wem")
private func sdieWwiseDecodeWem(_ wem: UnsafePointer<UInt8>?, _ size: Int,
                                _ outSamples: UnsafeMutablePointer<UnsafeMutablePointer<Float>?>?,
                                _ outFrames: UnsafeMutablePointer<Int>?,
                                _ outChannels: UnsafeMutablePointer<UInt32>?,
                                _ outRate: UnsafeMutablePointer<UInt32>?) -> Int32

@_silgen_name("sdie_audio_free")
private func sdieAudioFree(_ samples: UnsafeMutablePointer<Float>?)

/// Real Wwise audio from the user's own PCK files (2.3.0): clean-room
/// reconstruction + stb_vorbis in C++, played through AVAudioEngine.
/// Sounds are addressed by media id until the HIRC event layer lands.
@MainActor
final class GameAudioPlayer: ObservableObject {
    @Published var status = "Audio: noch nicht geladen"
    private let engine = AVAudioEngine()
    private let musicNode = AVAudioPlayerNode()
    private let sfxNode = AVAudioPlayerNode()
    private var started = false
    private var folderURL: URL?

    // Verified offline against the user's files: stereo music stream in
    // SFX.pck, Wei voice line in English(US).pck, mono SFX stream.
    private let musicId: UInt32 = 2180253
    private let voiceId: UInt32 = 100753
    private let sfxId: UInt32 = 129282

    func attach(folderURL: URL?) {
        guard let folderURL, self.folderURL != folderURL else { return }
        self.folderURL = folderURL
        status = "Audio: bereit (echte Wwise-Sounds)"
    }

    private func ensureEngine() -> Bool {
        if started { return true }
        engine.attach(musicNode)
        engine.attach(sfxNode)
        engine.connect(musicNode, to: engine.mainMixerNode, format: nil)
        engine.connect(sfxNode, to: engine.mainMixerNode, format: nil)
        do {
            try AVAudioSession.sharedInstance().setCategory(.playback,
                                                            mode: .default)
            try AVAudioSession.sharedInstance().setActive(true)
            try engine.start()
            started = true
            return true
        } catch {
            status = "Audio-Fehler: \(error.localizedDescription)"
            return false
        }
    }

    /// Finds a .pck by name under the game folder (case-insensitive).
    private func pckURL(named name: String) -> URL? {
        guard let folderURL else { return nil }
        let fm = FileManager.default
        guard let enumerator = fm.enumerator(
            at: folderURL, includingPropertiesForKeys: nil) else { return nil }
        for case let url as URL in enumerator
        where url.lastPathComponent.lowercased() == name {
            return url
        }
        return nil
    }

    private func decode(pckName: String, streamId: UInt32)
        -> AVAudioPCMBuffer?
    {
        guard let url = pckURL(named: pckName),
              let handle = try? FileHandle(forReadingFrom: url) else {
            status = "Audio: \(pckName) nicht gefunden"
            return nil
        }
        defer { try? handle.close() }
        // AKPK header is well under 8 MB for these files.
        guard let header = try? handle.read(upToCount: 8 * 1024 * 1024),
              !header.isEmpty else { return nil }
        var offset: UInt32 = 0
        var size: UInt32 = 0
        let found = header.withUnsafeBytes { raw in
            sdieWwisePckFind(raw.baseAddress?.assumingMemoryBound(to: UInt8.self),
                             raw.count, streamId, &offset, &size)
        }
        guard found == 1, size > 0, size < 64 * 1024 * 1024 else {
            status = "Audio: Stream \(streamId) nicht gefunden"
            return nil
        }
        try? handle.seek(toOffset: UInt64(offset))
        guard let wem = try? handle.read(upToCount: Int(size)),
              wem.count == Int(size) else { return nil }
        var samples: UnsafeMutablePointer<Float>?
        var frames = 0
        var channels: UInt32 = 0
        var rate: UInt32 = 0
        let ok = wem.withUnsafeBytes { raw in
            sdieWwiseDecodeWem(
                raw.baseAddress?.assumingMemoryBound(to: UInt8.self),
                raw.count, &samples, &frames, &channels, &rate)
        }
        guard ok == 1, let samples, frames > 0, channels > 0, rate > 0 else {
            status = "Audio: Dekodierung fehlgeschlagen"
            return nil
        }
        defer { sdieAudioFree(samples) }
        let useChannels = min(Int(channels), 2)
        guard let format = AVAudioFormat(
                standardFormatWithSampleRate: Double(rate),
                channels: AVAudioChannelCount(useChannels)),
              let buffer = AVAudioPCMBuffer(
                pcmFormat: format,
                frameCapacity: AVAudioFrameCount(frames)) else { return nil }
        buffer.frameLength = AVAudioFrameCount(frames)
        for channel in 0..<useChannels {
            guard let dst = buffer.floatChannelData?[channel] else { continue }
            for frame in 0..<frames {
                dst[frame] = samples[frame * Int(channels) + channel]
            }
        }
        return buffer
    }

    func playMusic() {
        guard ensureEngine(),
              let buffer = decode(pckName: "sfx.pck", streamId: musicId)
        else { return }
        musicNode.stop()
        musicNode.scheduleBuffer(buffer, at: nil, options: .loops)
        musicNode.volume = 0.5
        musicNode.play()
        status = "Audio: echte Spielmusik läuft"
    }

    func playVoice() {
        guard ensureEngine(),
              let buffer = decode(pckName: "english(us).pck",
                                  streamId: voiceId) else { return }
        sfxNode.scheduleBuffer(buffer, at: nil, options: [])
        sfxNode.play()
        status = "Audio: echte Wei-Stimme"
    }

    func playSfx() {
        guard ensureEngine(),
              let buffer = decode(pckName: "sfx.pck", streamId: sfxId)
        else { return }
        sfxNode.scheduleBuffer(buffer, at: nil, options: [])
        sfxNode.play()
        status = "Audio: echter SFX-Sound"
    }

    func stopAll() {
        musicNode.stop()
        sfxNode.stop()
        status = "Audio: gestoppt"
    }
}

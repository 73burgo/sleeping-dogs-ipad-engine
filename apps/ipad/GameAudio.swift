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

// HIRC event layer (2.4): Event -> Play action -> container -> media.
@_silgen_name("sdie_hirc_create")
private func sdieHircCreate() -> UnsafeMutableRawPointer?

@_silgen_name("sdie_hirc_add_bank")
private func sdieHircAddBank(_ index: UnsafeMutableRawPointer?,
                             _ bank: UnsafePointer<UInt8>?,
                             _ size: Int) -> Int32

@_silgen_name("sdie_hirc_pck_banks")
private func sdieHircPckBanks(_ header: UnsafePointer<UInt8>?, _ size: Int,
                              _ outBankIds: UnsafeMutablePointer<UInt32>?,
                              _ outOffsets: UnsafeMutablePointer<UInt32>?,
                              _ outSizes: UnsafeMutablePointer<UInt32>?,
                              _ maxOut: Int32) -> Int32

@_silgen_name("sdie_hirc_resolve_event_name")
private func sdieHircResolveEventName(
    _ index: UnsafeMutableRawPointer?, _ name: UnsafePointer<CChar>?,
    _ seed: UInt32, _ outMediaIds: UnsafeMutablePointer<UInt32>?,
    _ outStreamTypes: UnsafeMutablePointer<UInt32>?,
    _ outBankIds: UnsafeMutablePointer<UInt32>?,
    _ outOffsetsInBank: UnsafeMutablePointer<UInt32>?,
    _ outMediaSizes: UnsafeMutablePointer<UInt32>?,
    _ maxOut: Int32) -> Int32

@_silgen_name("sdie_hirc_stats")
private func sdieHircStats(_ index: UnsafeMutableRawPointer?,
                           _ outBanks: UnsafeMutablePointer<UInt32>?,
                           _ outObjects: UnsafeMutablePointer<UInt32>?,
                           _ outEvents: UnsafeMutablePointer<UInt32>?)

/// Real Wwise audio from the user's own PCK files (2.3.0): clean-room
/// reconstruction + stb_vorbis in C++, played through AVAudioEngine.
/// Since 2.4 sounds are addressed by game event (HIRC): playEvent
/// resolves Event -> Play action -> container -> media in C++ and
/// plays the embedded or streamed WEM it finds. The fixed media-id
/// sounds below remain as a fallback/demo.
@MainActor
final class GameAudioPlayer: ObservableObject {
    @Published var status = "Audio: noch nicht geladen"
    private let engine = AVAudioEngine()
    private let musicNode = AVAudioPlayerNode()
    private let sfxNode = AVAudioPlayerNode()
    private var started = false
    private var folderURL: URL?
    // HIRC index over all banks of SFX.pck, built lazily on first
    // event. bankOffsets maps a bank id to its offset in SFX.pck so
    // embedded media can be read at bankOffset + offsetInBank.
    private var hircIndex: UnsafeMutableRawPointer?
    private var hircLoadedForFolder: URL?
    private var bankOffsets: [UInt32: UInt32] = [:]
    private var eventSeed: UInt32 = 1
    private var bufferCache: [UInt32: AVAudioPCMBuffer] = [:]
    // Pool so layered event sounds (blend/actor-mixer children, gun
    // shot + tail, ...) play simultaneously instead of queueing.
    private let eventNodes = (0..<8).map { _ in AVAudioPlayerNode() }
    private var nextEventNode = 0

    // Verified offline against the user's files: stereo music stream in
    // SFX.pck, Wei voice line in English(US).pck, mono SFX stream.
    private let musicId: UInt32 = 2180253
    private let voiceId: UInt32 = 100753
    private let sfxId: UInt32 = 129282

    func attach(folderURL: URL?) {
        guard let folderURL, self.folderURL != folderURL else { return }
        self.folderURL = folderURL
        hircIndex = nil
        hircLoadedForFolder = nil
        bankOffsets.removeAll()
        bufferCache.removeAll()
        status = "Audio: bereit (echte Wwise-Sounds)"
    }

    private func ensureEngine() -> Bool {
        if started { return true }
        engine.attach(musicNode)
        engine.attach(sfxNode)
        engine.connect(musicNode, to: engine.mainMixerNode, format: nil)
        engine.connect(sfxNode, to: engine.mainMixerNode, format: nil)
        for node in eventNodes {
            engine.attach(node)
            engine.connect(node, to: engine.mainMixerNode, format: nil)
        }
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
        return decodeWem(wem)
    }

    /// Decodes one WEM (streamed or embedded in a bank) to a buffer.
    private func decodeWem(_ wem: Data) -> AVAudioPCMBuffer? {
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

    // MARK: - HIRC events (2.4)

    /// Builds the HIRC index from every bank in SFX.pck. Only each
    /// bank's BKHD+HIRC chunks are read (seeking over the embedded
    /// media), so this stays a few MB of IO for 656 banks.
    @discardableResult
    func loadHircEvents() -> Bool {
        if hircIndex != nil, hircLoadedForFolder == folderURL {
            return true
        }
        guard let url = pckURL(named: "sfx.pck"),
              let handle = try? FileHandle(forReadingFrom: url) else {
            status = "Audio: sfx.pck nicht gefunden (Events)"
            return false
        }
        defer { try? handle.close() }
        guard let header = try? handle.read(upToCount: 8 * 1024 * 1024),
              !header.isEmpty else { return false }
        let capacity = 4096
        var bankIds = [UInt32](repeating: 0, count: capacity)
        var bankFileOffsets = [UInt32](repeating: 0, count: capacity)
        var bankSizes = [UInt32](repeating: 0, count: capacity)
        let total = header.withUnsafeBytes { raw in
            sdieHircPckBanks(
                raw.baseAddress?.assumingMemoryBound(to: UInt8.self),
                raw.count, &bankIds, &bankFileOffsets, &bankSizes,
                Int32(capacity))
        }
        guard total > 0 else {
            status = "Audio: keine Banken in sfx.pck"
            return false
        }
        guard let index = sdieHircCreate() else { return false }
        bankOffsets.removeAll()
        var added = 0
        for i in 0..<min(Int(total), capacity) {
            bankOffsets[bankIds[i]] = bankFileOffsets[i]
            // Walk the bank's chunks, keeping BKHD and HIRC only.
            var synthetic = Data()
            var remaining = Int(bankSizes[i])
            var position = UInt64(bankFileOffsets[i])
            while remaining >= 8 {
                try? handle.seek(toOffset: position)
                guard let chunkHeader = try? handle.read(upToCount: 8),
                      chunkHeader.count == 8 else { break }
                let chunkSize = Int(chunkHeader.withUnsafeBytes {
                    $0.loadUnaligned(fromByteOffset: 4, as: UInt32.self)
                }.littleEndian)
                guard chunkSize <= remaining - 8 else {
                    break
                }
                let fourCc = String(bytes: chunkHeader.prefix(4),
                                    encoding: .ascii) ?? ""
                if fourCc == "BKHD" || fourCc == "HIRC" {
                    guard let payload =
                            try? handle.read(upToCount: chunkSize),
                          payload.count == chunkSize else { break }
                    synthetic.append(chunkHeader)
                    synthetic.append(payload)
                }
                position += UInt64(8 + chunkSize)
                remaining -= 8 + chunkSize
            }
            if !synthetic.isEmpty {
                let ok = synthetic.withUnsafeBytes { raw in
                    sdieHircAddBank(
                        index,
                        raw.baseAddress?.assumingMemoryBound(to: UInt8.self),
                        raw.count)
                }
                if ok == 1 { added += 1 }
            }
        }
        guard added > 0 else {
            status = "Audio: HIRC-Index leer"
            return false
        }
        hircIndex = index
        hircLoadedForFolder = folderURL
        var banks: UInt32 = 0
        var objects: UInt32 = 0
        var events: UInt32 = 0
        sdieHircStats(index, &banks, &objects, &events)
        status = "Audio: \(events) Spiel-Events bereit (\(banks) Banken)"
        return true
    }

    /// Buffer for one resolved media id, cached. Embedded media is
    /// read from its bank inside SFX.pck; streamed/prefetch media
    /// comes from the .pck stream index.
    private func bufferForEventSound(mediaId: UInt32, streamType: UInt32,
                                     bankId: UInt32,
                                     offsetInBank: UInt32,
                                     mediaSize: UInt32)
        -> AVAudioPCMBuffer?
    {
        if let cached = bufferCache[mediaId] { return cached }
        let buffer: AVAudioPCMBuffer?
        if streamType == 0 {
            guard let bankOffset = bankOffsets[bankId],
                  mediaSize > 0, mediaSize < 64 * 1024 * 1024,
                  let url = pckURL(named: "sfx.pck"),
                  let handle = try? FileHandle(forReadingFrom: url)
            else { return nil }
            defer { try? handle.close() }
            try? handle.seek(toOffset: UInt64(bankOffset)
                             + UInt64(offsetInBank))
            guard let wem = try? handle.read(upToCount: Int(mediaSize)),
                  wem.count == Int(mediaSize) else { return nil }
            buffer = decodeWem(wem)
        } else {
            buffer = decode(pckName: "sfx.pck", streamId: mediaId)
        }
        if let buffer {
            if bufferCache.count > 128 { bufferCache.removeAll() }
            bufferCache[mediaId] = buffer
        }
        return buffer
    }

    /// Plays a real game event by name, e.g. "Play_sp_accept",
    /// "PLAY_FOOTSTEPS", "play_gunshot_single_ai". The name is hashed
    /// the Wwise way in C++; random/switch containers pick a child
    /// per call, layered children play simultaneously. Events without
    /// a Play action (stop_*, set_state_*) produce no sound here.
    func playEvent(named name: String) {
        guard ensureEngine(), loadHircEvents(), let hircIndex else {
            return
        }
        eventSeed &+= 1
        let capacity = 16
        var mediaIds = [UInt32](repeating: 0, count: capacity)
        var streamTypes = [UInt32](repeating: 0, count: capacity)
        var bankIds = [UInt32](repeating: 0, count: capacity)
        var offsets = [UInt32](repeating: 0, count: capacity)
        var sizes = [UInt32](repeating: 0, count: capacity)
        let count = name.withCString { cName in
            sdieHircResolveEventName(hircIndex, cName, eventSeed,
                                     &mediaIds, &streamTypes, &bankIds,
                                     &offsets, &sizes, Int32(capacity))
        }
        guard count > 0 else {
            status = "Audio: Event \(name) ohne Sound"
            return
        }
        var played = 0
        for i in 0..<Int(count) {
            guard let buffer = bufferForEventSound(
                    mediaId: mediaIds[i], streamType: streamTypes[i],
                    bankId: bankIds[i], offsetInBank: offsets[i],
                    mediaSize: sizes[i]) else { continue }
            let node = eventNodes[nextEventNode % eventNodes.count]
            nextEventNode += 1
            node.scheduleBuffer(buffer, at: nil, options: [])
            node.play()
            played += 1
        }
        status = played > 0
            ? "Audio: Event \(name) (\(played) Sounds)"
            : "Audio: Event \(name) nicht dekodierbar"
    }

    // Verified event names from the game data, for UI/gameplay hooks.
    func playUiAccept() { playEvent(named: "Play_sp_accept") }
    func playUiBack() { playEvent(named: "Play_sp_back") }
    func playFootstep() { playEvent(named: "PLAY_FOOTSTEPS") }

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
        for node in eventNodes { node.stop() }
        status = "Audio: gestoppt"
    }
}

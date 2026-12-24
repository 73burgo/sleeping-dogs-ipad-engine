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

// Gameplay cue catalog (2.5.0, AudioPlayback.cpp): cue index ->
// verified Wwise event name + anti-spam interval, engine loop event
// per vehicle class. Order matches sdie::GameAudioCue.
@_silgen_name("sdie_audio_cue_event")
private func sdieAudioCueEvent(_ cue: Int32) -> UnsafePointer<CChar>?

@_silgen_name("sdie_audio_cue_min_interval")
private func sdieAudioCueMinInterval(_ cue: Int32) -> Float

@_silgen_name("sdie_audio_engine_event")
private func sdieAudioEngineEvent(
    _ vehicleClass: UnsafePointer<CChar>?) -> UnsafePointer<CChar>?

/// Gameplay sound cues (2.5.0). Raw values match the C++ catalog;
/// every event was verified against the real SFX.pck banks and a
/// cue that does not resolve at runtime is a graceful no-op.
enum GameAudioCue: Int32 {
    case footstep = 0
    case punchSwing, kickSwing, punchHit, punchHitHard, kickHit
    case boneBreak, block, hitTaken, hitTakenHard
    case uiAccept, uiBack, uiClick
    case carDoorOpen, carDoorClose, carDoorSwing
    case missionComplete, objectiveComplete, uiSuccess
}

/// Real Wwise audio from the user's own PCK files (2.3.0): clean-room
/// reconstruction + stb_vorbis in C++, played through AVAudioEngine.
/// Since 2.4 sounds are addressed by game event (HIRC): playEvent
/// resolves Event -> Play action -> container -> media in C++ and
/// plays the embedded or streamed WEM it finds. The fixed media-id
/// sounds below remain as a fallback/demo.
@MainActor
final class GameAudioPlayer: ObservableObject {
    /// Shared instance so gameplay hooks (PlayableGameView
    /// coordinator, menus) play through the same engine/index.
    /// ContentView owns it as a StateObject and attaches the folder.
    static let shared = GameAudioPlayer()
    @Published var status = "Audio: noch nicht geladen"
    private let engine = AVAudioEngine()
    private let musicNode = AVAudioPlayerNode()
    private let sfxNode = AVAudioPlayerNode()
    private var started = false
    private var attached = false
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
    // Vehicle engine blend loop (2.5.0): one layer of the verified
    // play_<class>_engine event, looped, pitch/volume follow speed.
    private let engineNode = AVAudioPlayerNode()
    private let enginePitch = AVAudioUnitTimePitch()
    private var engineRunning = false
    private var engineSpeed: Float = -1
    private var lastCueAt: [Int32: Date] = [:]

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
        // Attach/connect exactly once: re-attaching an already
        // attached node raises an ObjC exception. If start()
        // failed once, later clicks must only retry start().
        if !attached {
        attached = true
        engine.attach(musicNode)
        engine.attach(sfxNode)
        engine.connect(musicNode, to: engine.mainMixerNode, format: nil)
        engine.connect(sfxNode, to: engine.mainMixerNode, format: nil)
        for node in eventNodes {
            engine.attach(node)
            engine.connect(node, to: engine.mainMixerNode, format: nil)
        }
        engine.attach(engineNode)
        engine.attach(enginePitch)
        engine.connect(engineNode, to: enginePitch, format: nil)
        engine.connect(enginePitch, to: engine.mainMixerNode,
                       format: nil)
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
        guard ok == 1, let samples, frames > 0,
              frames < 200_000_000, channels > 0, channels <= 8,
              rate >= 8000, rate <= 192000 else {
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


    /// AVAudioPlayerNode raises an ObjC exception (hard crash, not a
    /// Swift error) when a scheduled buffer's format differs from
    /// the node's connection format. Nodes are connected with
    /// format:nil (= mixer format, typically 48 kHz stereo) while
    /// Wwise media is often 44.1 kHz and/or mono, so every buffer
    /// is converted to the mixer format before scheduling. This
    /// was the 2.6 "crashes on every click" bug: menu buttons play
    /// the UI cue before their action.
    private func mixerBuffer(_ buffer: AVAudioPCMBuffer)
        -> AVAudioPCMBuffer?
    {
        let target = engine.mainMixerNode.outputFormat(forBus: 0)
        if buffer.format == target { return buffer }
        guard target.sampleRate > 0, target.channelCount > 0,
              buffer.format.sampleRate > 0,
              let converter = AVAudioConverter(
                from: buffer.format, to: target) else { return nil }
        let ratio = target.sampleRate / buffer.format.sampleRate
        let capacity = AVAudioFrameCount(
            Double(buffer.frameLength) * ratio) + 4096
        guard let output = AVAudioPCMBuffer(
            pcmFormat: target, frameCapacity: capacity) else {
            return nil
        }
        var consumed = false
        var error: NSError?
        let status = converter.convert(to: output, error: &error) {
            _, outStatus in
            if consumed {
                outStatus.pointee = .noDataNow
                return nil
            }
            consumed = true
            outStatus.pointee = .haveData
            return buffer
        }
        guard status != .error, output.frameLength > 0 else {
            return nil
        }
        return output
    }

    @discardableResult
    private func schedule(_ buffer: AVAudioPCMBuffer,
                          on node: AVAudioPlayerNode,
                          loops: Bool = false) -> Bool {
        guard let converted = mixerBuffer(buffer) else { return false }
        node.scheduleBuffer(converted, at: nil,
                            options: loops ? .loops : [])
        return true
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
        _ = playEvent(named: name, maxSounds: 16, volume: 1)
    }

    @discardableResult
    private func playEvent(named name: String, maxSounds: Int,
                           volume: Float) -> Bool {
        guard ensureEngine(), loadHircEvents(), let hircIndex else {
            return false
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
            return false
        }
        var played = 0
        for i in 0..<min(Int(count), maxSounds) {
            guard let buffer = bufferForEventSound(
                    mediaId: mediaIds[i], streamType: streamTypes[i],
                    bankId: bankIds[i], offsetInBank: offsets[i],
                    mediaSize: sizes[i]) else { continue }
            let node = eventNodes[nextEventNode % eventNodes.count]
            nextEventNode += 1
            node.volume = volume
            guard schedule(buffer, on: node) else { continue }
            node.play()
            played += 1
        }
        status = played > 0
            ? "Audio: Event \(name) (\(played) Sounds)"
            : "Audio: Event \(name) nicht dekodierbar"
        return played > 0
    }

    // MARK: - Gameplay hooks (2.5.0)

    /// Plays one catalog cue with its anti-spam interval. Missing
    /// files / unresolved events are a silent no-op (status text
    /// only), so hooks can fire unconditionally.
    func playCue(_ cue: GameAudioCue, volume: Float = 1) {
        let now = Date()
        let interval = sdieAudioCueMinInterval(cue.rawValue)
        if interval > 0, let last = lastCueAt[cue.rawValue],
           now.timeIntervalSince(last) < Double(interval) {
            return
        }
        guard let event = sdieAudioCueEvent(cue.rawValue) else { return }
        lastCueAt[cue.rawValue] = now
        _ = playEvent(named: String(cString: event), maxSounds: 4,
                      volume: volume)
    }

    func playUiAccept() { playCue(.uiAccept) }
    func playUiBack() { playCue(.uiBack) }
    func playFootstep() { playCue(.footstep, volume: 0.8) }

    /// Nonisolated entry for the Metal coordinator / menu actions:
    /// hops to the main actor, never blocks the render loop.
    nonisolated func playGameplayCue(_ cue: GameAudioCue,
                                     volume: Float = 1) {
        Task { @MainActor [weak self] in
            self?.playCue(cue, volume: volume)
        }
    }

    /// Starts the verified per-class engine blend loop. Only the
    /// first blend layer loops (the original crossfades 5-15 layers
    /// by RPM); pitch/volume follow speed in updateEngine.
    func startEngineLoop(vehicleClass: String = "suv") {
        guard ensureEngine(), loadHircEvents(), let hircIndex,
              !engineRunning else { return }
        let name = vehicleClass.withCString { cClass in
            sdieAudioEngineEvent(cClass).map { String(cString: $0) }
        } ?? "play_suv_engine"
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
        guard count > 0,
              let buffer = bufferForEventSound(
                mediaId: mediaIds[0], streamType: streamTypes[0],
                bankId: bankIds[0], offsetInBank: offsets[0],
                mediaSize: sizes[0]) else {
            status = "Audio: Motor-Event \(name) ohne Sound"
            return
        }
        engineNode.stop()
        guard schedule(buffer, on: engineNode, loops: true) else {
            return
        }
        engineNode.volume = 0.35
        enginePitch.rate = 0.8
        engineNode.play()
        engineRunning = true
        engineSpeed = -1
        status = "Audio: Motor läuft (\(name))"
    }

    func updateEngine(speedMetersPerSecond speed: Float) {
        guard engineRunning, abs(speed - engineSpeed) > 1.5 else {
            return
        }
        engineSpeed = speed
        let t = min(abs(speed) / 28, 1)
        enginePitch.rate = 0.8 + t * 1.1
        engineNode.volume = 0.35 + t * 0.4
    }

    func stopEngineLoop() {
        engineNode.stop()
        engineRunning = false
        engineSpeed = -1
    }

    nonisolated func startEngine() {
        Task { @MainActor [weak self] in self?.startEngineLoop() }
    }
    nonisolated func stopEngine() {
        Task { @MainActor [weak self] in self?.stopEngineLoop() }
    }
    nonisolated func engineSpeedChanged(_ speed: Float) {
        Task { @MainActor [weak self] in
            self?.updateEngine(speedMetersPerSecond: speed)
        }
    }

    // Static hook entry points for the Metal coordinator: the
    // shared instance is only touched on the main actor.
    nonisolated static func cue(_ cue: GameAudioCue,
                                volume: Float = 1) {
        Task { @MainActor in shared.playCue(cue, volume: volume) }
    }
    nonisolated static func engineStart() {
        Task { @MainActor in shared.startEngineLoop() }
    }
    nonisolated static func engineStop() {
        Task { @MainActor in shared.stopEngineLoop() }
    }
    nonisolated static func engineSpeed(_ speed: Float) {
        Task { @MainActor in
            shared.updateEngine(speedMetersPerSecond: speed)
        }
    }

    func playMusic() {
        guard ensureEngine(),
              let buffer = decode(pckName: "sfx.pck", streamId: musicId)
        else { return }
        musicNode.stop()
        guard schedule(buffer, on: musicNode, loops: true) else {
            return
        }
        musicNode.volume = 0.5
        musicNode.play()
        status = "Audio: echte Spielmusik läuft"
    }

    func playVoice() {
        guard ensureEngine(),
              let buffer = decode(pckName: "english(us).pck",
                                  streamId: voiceId) else { return }
        guard schedule(buffer, on: sfxNode) else { return }
        sfxNode.play()
        status = "Audio: echte Wei-Stimme"
    }

    func playSfx() {
        guard ensureEngine(),
              let buffer = decode(pckName: "sfx.pck", streamId: sfxId)
        else { return }
        guard schedule(buffer, on: sfxNode) else { return }
        sfxNode.play()
        status = "Audio: echter SFX-Sound"
    }

    func stopAll() {
        musicNode.stop()
        sfxNode.stop()
        stopEngineLoop()
        for node in eventNodes { node.stop() }
        status = "Audio: gestoppt"
    }
}

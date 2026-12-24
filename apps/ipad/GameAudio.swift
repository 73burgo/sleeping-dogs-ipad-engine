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

// Teil C bridges: HIRC lifecycle/stop actions, long-form music/
// ambient catalog, categories, 3D gain/pan, stereo downmix and
// NIS dialogue cue timing (all verified in core host tests).
@_silgen_name("sdie_hirc_destroy")
private func sdieHircDestroy(_ index: UnsafeMutableRawPointer?)

@_silgen_name("sdie_hirc_event_action_types")
private func sdieHircEventActionTypes(
    _ index: UnsafeMutableRawPointer?, _ name: UnsafePointer<CChar>?,
    _ outTypes: UnsafeMutablePointer<UInt8>?, _ maxOut: Int32) -> Int32

@_silgen_name("sdie_audio_longform_event")
private func sdieAudioLongformEvent(_ kind: Int32) -> UnsafePointer<CChar>?

@_silgen_name("sdie_audio_longform_stop_event")
private func sdieAudioLongformStopEvent(
    _ kind: Int32) -> UnsafePointer<CChar>?

@_silgen_name("sdie_audio_longform_category")
private func sdieAudioLongformCategory(_ kind: Int32) -> Int32

@_silgen_name("sdie_audio_cue_category")
private func sdieAudioCueCategory(_ cue: Int32) -> Int32

@_silgen_name("sdie_audio_spatial")
private func sdieAudioSpatial(
    _ listenerPos: UnsafePointer<Float>?,
    _ listenerForward: UnsafePointer<Float>?,
    _ sourcePos: UnsafePointer<Float>?,
    _ minDistance: Float, _ maxDistance: Float,
    _ out: UnsafeMutablePointer<Float>?)

@_silgen_name("sdie_audio_downmix_stereo")
private func sdieAudioDownmixStereo(
    _ interleaved: UnsafePointer<Float>?, _ frames: Int,
    _ channels: UInt32,
    _ outStereo: UnsafeMutablePointer<Float>?) -> Int

@_silgen_name("sdie_wem_cue_times")
private func sdieWemCueTimes(
    _ wem: UnsafePointer<UInt8>?, _ size: Int,
    _ outSeconds: UnsafeMutablePointer<Float>?, _ maxOut: Int32) -> Int32

@_silgen_name("sdie_wem_cue_label")
private func sdieWemCueLabel(
    _ wem: UnsafePointer<UInt8>?, _ size: Int,
    _ cueIndex: Int32) -> UnsafePointer<CChar>?

/// Original audio option categories (german_Front-End:
/// MUSIK-/DIALOG-/SPEZIALEFFEKT-/RADIO-LAUTSTAERKE). Raw values
/// match sdie::AudioCategory. Master is an engine addition; the
/// original has no master slider.
enum GameAudioCategory: Int32 {
    case music = 0
    case dialogue
    case sfx
    case radio
}

/// Long-form music/ambient kinds. Raw values match
/// sdie::LongFormAudio; every event name was verified against
/// the real SFX.pck HIRC index. Radio has no verified start
/// event (mus_radio_station_%d is a switch name), so it stays
/// silent instead of inventing a sound.
enum GameLongFormAudio: Int32 {
    case menuMusic = 0
    case pauseMusic
    case loadingLoop
    case scoreA
    case scoreB
    case scoreC
    case scoreD
    case scoreE
    case cityAmbient
    case wind
    case radio
}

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
    // Persisted audio settings (original categories + master).
    @Published var masterVolume: Float = 1 {
        didSet { persistSettings(); applyCategoryVolumes() }
    }
    @Published var musicVolume: Float = 1 {
        didSet { persistSettings(); applyCategoryVolumes() }
    }
    @Published var dialogueVolume: Float = 1 {
        didSet { persistSettings(); applyCategoryVolumes() }
    }
    @Published var sfxVolume: Float = 1 {
        didSet { persistSettings(); applyCategoryVolumes() }
    }
    @Published var radioVolume: Float = 1 {
        didSet { persistSettings(); applyCategoryVolumes() }
    }
    /// Current NIS dialogue cue (speaker line label + index),
    /// driven by the real WEM cue sample positions. The German
    /// subtitle text mapping (cue -> german_NIS key) is still
    /// open, so no subtitle text is invented here.
    @Published var dialogueCueLabel = ""
    @Published var dialogueCueIndex = -1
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
    // Cache key includes stream type + bank: the same media id
    // can exist embedded in several banks with different bodies
    // (Teil C root cause for wrong-variant sounds).
    private var bufferCache: [String: AVAudioPCMBuffer] = [:]
    /// Approximate cached PCM bytes (stereo float). Long music
    /// buffers are tens of MB each; the old count-only cap
    /// (128) could pin gigabytes before evicting.
    private var bufferCacheBytes = 0
    private var pckURLCache: [String: URL] = [:]
    /// Incremented on every dialogue start/stop/attach so a
    /// slow background decode can never overwrite a newer
    /// dialogue (or play after stop/folder change).
    private var dialogueGeneration = 0
    /// Long-form loops currently started (by kind raw value);
    /// starting the same kind twice must not stack duplicates.
    private var activeLongForm: Set<Int32> = []
    private var nodeEventName: [ObjectIdentifier: String] = [:]
    private var nodeCategory: [ObjectIdentifier: GameAudioCategory] = [:]
    private var nodeBaseVolume: [ObjectIdentifier: Float] = [:]
    private let dialogueNode = AVAudioPlayerNode()
    private var dialogueCueWork: [DispatchWorkItem] = []
    private var musicDucked = false
    // Pool so layered event sounds (blend/actor-mixer children, gun
    // shot + tail, ...) play simultaneously instead of queueing.
    private let eventNodes = (0..<8).map { _ in AVAudioPlayerNode() }
    private var nextEventNode = 0
    // Dedicated pool for long-form loops (ambient/score/wind):
    // on the shared cue pool a footstep eventually stole the
    // ambient loop's node and silenced it mid-game.
    private let longFormNodes = (0..<4).map { _ in AVAudioPlayerNode() }
    private var nextLongFormNode = 0
    // Vehicle engine blend loop (2.5.0): one layer of the verified
    // play_<class>_engine event, looped, pitch/volume follow speed.
    // Engine blend layers: the verified play_<class>_engine
    // event resolves to 5-15 layered loops; all of them loop
    // (capped at the pool size), each through its own pitch
    // unit, instead of the old single-layer loop.
    private let engineLayers: [(node: AVAudioPlayerNode,
                                pitch: AVAudioUnitTimePitch)] =
        (0..<8).map { _ in (AVAudioPlayerNode(),
                            AVAudioUnitTimePitch()) }
    private var engineRunning = false
    private var engineSpeed: Float = -1
    private var lastCueAt: [Int32: Date] = [:]

    init() {
        let defaults = UserDefaults.standard
        func stored(_ key: String) -> Float {
            guard defaults.object(forKey: key) != nil else { return 1 }
            let value = defaults.float(forKey: key)
            // Corrupt/old defaults must not put sliders or
            // gains outside 0...1 (or NaN).
            return value.isFinite ? min(1, max(0, value)) : 1
        }
        masterVolume = stored("sd.audio.master")
        musicVolume = stored("sd.audio.music")
        dialogueVolume = stored("sd.audio.dialogue")
        sfxVolume = stored("sd.audio.sfx")
        radioVolume = stored("sd.audio.radio")
        // Phone call / Siri interruption: pause the engine and
        // resume afterwards instead of staying silent forever.
        NotificationCenter.default.addObserver(
            forName: AVAudioSession.interruptionNotification,
            object: AVAudioSession.sharedInstance(), queue: .main
        ) { [weak self] notification in
            guard let self,
                  let raw = notification.userInfo?[
                    AVAudioSessionInterruptionTypeKey] as? UInt,
                  let type = AVAudioSession.InterruptionType(
                    rawValue: raw) else { return }
            Task { @MainActor in
                if type == .began {
                    self.engine.pause()
                } else if self.started {
                    try? AVAudioSession.sharedInstance()
                        .setActive(true)
                    try? self.engine.start()
                }
            }
        }
    }

    private func persistSettings() {
        let defaults = UserDefaults.standard
        defaults.set(masterVolume, forKey: "sd.audio.master")
        defaults.set(musicVolume, forKey: "sd.audio.music")
        defaults.set(dialogueVolume, forKey: "sd.audio.dialogue")
        defaults.set(sfxVolume, forKey: "sd.audio.sfx")
        defaults.set(radioVolume, forKey: "sd.audio.radio")
    }

    func gain(for category: GameAudioCategory) -> Float {
        let categoryGain: Float
        switch category {
        case .music: categoryGain = musicVolume
        case .dialogue: categoryGain = dialogueVolume
        case .sfx: categoryGain = sfxVolume
        case .radio: categoryGain = radioVolume
        }
        func clamped(_ value: Float) -> Float {
            value.isFinite ? min(1, max(0, value)) : 0
        }
        return clamped(masterVolume) * clamped(categoryGain)
    }

    private func applyCategoryVolumes() {
        for node in eventNodes + longFormNodes +
            [musicNode, sfxNode, dialogueNode] {
            let key = ObjectIdentifier(node)
            guard let category = nodeCategory[key] else { continue }
            var volume = (nodeBaseVolume[key] ?? 1) *
                gain(for: category)
            if node === musicNode && musicDucked { volume *= 0.35 }
            node.volume = volume
        }
        for layer in engineLayers {
            // Same per-layer divisor as startEngineLoop: without
            // it the first slider/speed update made the engine
            // up to 4x louder than at start (clipping).
            layer.node.volume = engineBaseVolume *
                gain(for: .sfx) / engineLayerDivisor
        }
    }
    private var engineBaseVolume: Float = 0.35
    private var engineLayerDivisor: Float = 1

    func attach(folderURL: URL?) {
        guard let folderURL, self.folderURL != folderURL else { return }
        stopAll()
        self.folderURL = folderURL
        // Destroy the old HIRC index instead of leaking it on
        // every folder change (Teil C).
        if let hircIndex { sdieHircDestroy(hircIndex) }
        hircIndex = nil
        hircLoadedForFolder = nil
        bankOffsets.removeAll()
        bufferCache.removeAll()
        bufferCacheBytes = 0
        pckURLCache.removeAll()
        dialogueGeneration += 1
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
        for node in eventNodes + longFormNodes {
            engine.attach(node)
            engine.connect(node, to: engine.mainMixerNode, format: nil)
        }
        engine.attach(dialogueNode)
        engine.connect(dialogueNode, to: engine.mainMixerNode,
                       format: nil)
        for layer in engineLayers {
            engine.attach(layer.node)
            engine.attach(layer.pitch)
            engine.connect(layer.node, to: layer.pitch, format: nil)
            engine.connect(layer.pitch, to: engine.mainMixerNode,
                           format: nil)
        }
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
        // Cached: enumerating the whole game folder on every
        // cache-miss cue was pure main-thread waste.
        if let cached = pckURLCache[name] { return cached }
        let fm = FileManager.default
        guard let enumerator = fm.enumerator(
            at: folderURL, includingPropertiesForKeys: nil) else { return nil }
        for case let url as URL in enumerator
        where url.lastPathComponent.lowercased() == name {
            pckURLCache[name] = url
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
        // Always stereo via the core downmix: NIS dialogue is
        // 6ch/5.1 and the voice sits in the centre channel,
        // which the old first-two-channels copy dropped.
        guard let format = AVAudioFormat(
                standardFormatWithSampleRate: Double(rate),
                channels: 2),
              let buffer = AVAudioPCMBuffer(
                pcmFormat: format,
                frameCapacity: AVAudioFrameCount(frames)),
              let left = buffer.floatChannelData?[0],
              let right = buffer.floatChannelData?[1] else { return nil }
        buffer.frameLength = AVAudioFrameCount(frames)
        var interleaved = [Float](repeating: 0, count: frames * 2)
        let written = interleaved.withUnsafeMutableBufferPointer { out in
            sdieAudioDownmixStereo(samples, frames, channels,
                                   out.baseAddress)
        }
        guard written == frames else { return nil }
        for frame in 0..<frames {
            left[frame] = interleaved[frame * 2]
            right[frame] = interleaved[frame * 2 + 1]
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
            sdieHircDestroy(index)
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
        let cacheKey = "\(streamType)-\(bankId)-\(mediaId)"
        if let cached = bufferCache[cacheKey] { return cached }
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
            // Byte-capped cache (~96 MB stereo float PCM);
            // single buffers over ~32 MB (long music) are
            // played but not pinned in memory.
            let bytes = Int(buffer.frameLength) * 8
            if bytes <= 32 * 1024 * 1024 {
                if bufferCacheBytes + bytes > 96 * 1024 * 1024 {
                    bufferCache.removeAll()
                    bufferCacheBytes = 0
                }
                bufferCache[cacheKey] = buffer
                bufferCacheBytes += bytes
            }
        }
        return buffer
    }

    /// Plays a real game event by name, e.g. "Play_sp_accept",
    /// "PLAY_FOOTSTEPS", "play_gunshot_single_ai". The name is hashed
    /// the Wwise way in C++; random/switch containers pick a child
    /// per call, layered children play simultaneously. Events without
    /// a Play action (stop_*, set_state_*) produce no sound here.
    func playEvent(named name: String) {
        _ = playEvent(named: name, maxSounds: 16, volume: 1,
                      category: .sfx, pan: 0, loops: false,
                      dedicatedNode: nil)
    }

    /// Stops every node currently playing an event matching
    /// the given suffix (stop_mus_score stops
    /// Play_mus_score_a..e -- the needle is a prefix of the
    /// variant suffix there, so a plain hasSuffix never
    /// matched and score loops kept playing; Stop_mus_fe_lic
    /// stops PLAY_MUS_FE_LIC). Returns how many nodes stopped.
    @discardableResult
    func stopEvents(matchingSuffix suffix: String) -> Int {
        let needle = suffix.lowercased()
        var stopped = 0
        for node in eventNodes + longFormNodes + [musicNode, sfxNode] {
            let key = ObjectIdentifier(node)
            guard let event = nodeEventName[key] else { continue }
            let lowered = event.lowercased()
            guard lowered == needle || lowered.hasSuffix(needle) ||
                    lowered.contains(needle + "_") else { continue }
            node.stop()
            nodeEventName.removeValue(forKey: key)
            stopped += 1
        }
        return stopped
    }

    @discardableResult
    private func playEvent(named name: String, maxSounds: Int,
                           volume: Float,
                           category: GameAudioCategory,
                           pan: Float, loops: Bool,
                           dedicatedNode: AVAudioPlayerNode?) -> Bool {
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
            // Honour Stop actions (action type 1): stop_mus_*
            // events resolve to no media but must stop playback.
            var actionTypes = [UInt8](repeating: 0, count: 8)
            let actionCount = name.withCString { cName in
                sdieHircEventActionTypes(hircIndex, cName,
                                         &actionTypes, 8)
            }
            if actionCount > 0 &&
                actionTypes.prefix(Int(min(actionCount, 8)))
                    .contains(1) {
                let suffix = name.lowercased()
                    .replacingOccurrences(of: "stop_", with: "")
                let stopped = stopEvents(matchingSuffix: suffix)
                status = "Audio: Stop-Event \(name) (\(stopped) gestoppt)"
                return stopped > 0
            }
            status = "Audio: Event \(name) ohne Sound"
            return false
        }
        var played = 0
        for i in 0..<min(Int(count), maxSounds) {
            guard let buffer = bufferForEventSound(
                    mediaId: mediaIds[i], streamType: streamTypes[i],
                    bankId: bankIds[i], offsetInBank: offsets[i],
                    mediaSize: sizes[i]) else { continue }
            let node: AVAudioPlayerNode
            if let dedicatedNode, i == 0 {
                node = dedicatedNode
            } else if loops {
                // Loops live on their own pool so gameplay
                // cues cannot steal (silence) them.
                node = longFormNodes[
                    nextLongFormNode % longFormNodes.count]
                nextLongFormNode += 1
            } else {
                node = eventNodes[nextEventNode % eventNodes.count]
                nextEventNode += 1
            }
            // Stop before reuse: scheduling on a playing node
            // queues the buffer after the current sound, which
            // made rapid cues play late/duplicated (Teil C).
            node.stop()
            let key = ObjectIdentifier(node)
            nodeEventName[key] = name
            nodeCategory[key] = category
            nodeBaseVolume[key] = volume
            node.volume = volume * gain(for: category) *
                (node === musicNode && musicDucked ? 0.35 : 1)
            node.pan = min(1, max(-1, pan))
            guard schedule(buffer, on: node, loops: loops) else {
                continue
            }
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
        let category = GameAudioCategory(
            rawValue: sdieAudioCueCategory(cue.rawValue)) ?? .sfx
        _ = playEvent(named: String(cString: event), maxSounds: 4,
                      volume: volume, category: category, pan: 0,
                      loops: false, dedicatedNode: nil)
    }

    /// 3D cue: distance gain + equal-power pan from core
    /// (engine curve; original Wwise attenuation/RTPC curves
    /// are not decoded yet). Positions are game space
    /// (x east, y north, z up) or any consistent ground plane.
    func playCue(_ cue: GameAudioCue,
                 listenerPosition: SIMD3<Float>,
                 listenerForward: SIMD3<Float>,
                 sourcePosition: SIMD3<Float>,
                 minDistance: Float = 2, maxDistance: Float = 60) {
        var listener = [listenerPosition.x, listenerPosition.y,
                        listenerPosition.z]
        var forward = [listenerForward.x, listenerForward.y,
                       listenerForward.z]
        var source = [sourcePosition.x, sourcePosition.y,
                      sourcePosition.z]
        var out = [Float](repeating: 0, count: 4)
        sdieAudioSpatial(&listener, &forward, &source,
                         minDistance, maxDistance, &out)
        guard out[0] > 0.001 else { return }
        let now = Date()
        let interval = sdieAudioCueMinInterval(cue.rawValue)
        if interval > 0, let last = lastCueAt[cue.rawValue],
           now.timeIntervalSince(last) < Double(interval) {
            return
        }
        guard let event = sdieAudioCueEvent(cue.rawValue) else {
            return
        }
        lastCueAt[cue.rawValue] = now
        let category = GameAudioCategory(
            rawValue: sdieAudioCueCategory(cue.rawValue)) ?? .sfx
        _ = playEvent(named: String(cString: event), maxSounds: 4,
                      volume: out[0], category: category, pan: out[1],
                      loops: false, dedicatedNode: nil)
    }

    // MARK: - Long-form music / ambient / radio (Teil C)

    /// Starts a verified long-form event looped (menu music,
    /// pause music, loading loop, score, city ambient, wind).
    /// Radio returns false: no verified start event exists in
    /// the banks, so nothing is invented.
    @discardableResult
    func playLongForm(_ kind: GameLongFormAudio) -> Bool {
        guard let event = sdieAudioLongformEvent(kind.rawValue) else {
            status = "Audio: Radio-Event nicht verifiziert (offen)"
            return false
        }
        // Already running: a second start (menu re-entry,
        // enterGame) must not stack a duplicate loop.
        if activeLongForm.contains(kind.rawValue) { return true }
        let category = GameAudioCategory(
            rawValue: sdieAudioLongformCategory(kind.rawValue)) ?? .sfx
        if category == .music {
            // All music kinds share musicNode: starting one
            // replaces the others, so they are no longer
            // active (else returning to the menu would
            // no-op against a silent node).
            activeLongForm = activeLongForm.filter {
                GameAudioCategory(rawValue:
                    sdieAudioLongformCategory($0)) != .music
            }
        }
        let dedicated = category == .music ? musicNode : nil
        let started = playEvent(named: String(cString: event),
                                maxSounds: 8, volume: 1,
                                category: category,
                                pan: 0, loops: true,
                                dedicatedNode: dedicated)
        if started { activeLongForm.insert(kind.rawValue) }
        return started
    }

    func stopLongForm(_ kind: GameLongFormAudio) {
        activeLongForm.remove(kind.rawValue)
        if let stop = sdieAudioLongformStopEvent(kind.rawValue) {
            _ = playEvent(named: String(cString: stop),
                          maxSounds: 1, volume: 1, category: .music,
                          pan: 0, loops: false, dedicatedNode: nil)
        }
        if let event = sdieAudioLongformEvent(kind.rawValue) {
            _ = stopEvents(matchingSuffix: String(cString: event))
        }
    }

    func startMenuMusic() { _ = playLongForm(.menuMusic) }
    func stopMenuMusic() { stopLongForm(.menuMusic) }
    func startCityAmbient() { _ = playLongForm(.cityAmbient) }
    func stopCityAmbient() { stopLongForm(.cityAmbient) }
    /// Vehicle radio: settings exist, playback stays off until
    /// the station switch event is decoded from the banks.
    @discardableResult
    func startRadio() -> Bool { playLongForm(.radio) }
    func stopRadio() { stopLongForm(.radio) }

    // MARK: - NIS dialogue stream + cue sync (Teil C)

    /// Plays a real NIS dialogue stream (6ch/32kHz in SFX.pck,
    /// downmixed with centre channel) and reports each spoken
    /// line at its exact WEM cue sample position. Decoding runs
    /// off the main actor (a 110 s stream must not freeze the
    /// menu); cue callbacks land on the main actor.
    func playDialogueStream(
        streamId: UInt32,
        onCue: ((Int, String) -> Void)? = nil) {
        guard ensureEngine(), let folderURL else { return }
        stopDialogue()
        dialogueGeneration += 1
        let generation = dialogueGeneration
        status = "Audio: Dialog wird geladen …"
        DispatchQueue.global(qos: .userInitiated).async {
            [weak self] in
            guard let self else { return }
            let decoded = Self.decodeStream(
                folderURL: folderURL, pckName: "sfx.pck",
                streamId: streamId)
            DispatchQueue.main.async {
                // A newer dialogue/stop/attach superseded this
                // decode while it ran in the background.
                guard self.dialogueGeneration == generation,
                      self.folderURL == folderURL else { return }
                guard let decoded else {
                    self.status = "Audio: Dialog-Stream nicht gefunden"
                    return
                }
                self.dialogueNode.stop()
                let key = ObjectIdentifier(self.dialogueNode)
                self.nodeCategory[key] = .dialogue
                self.nodeBaseVolume[key] = 1
                self.dialogueNode.volume = self.gain(for: .dialogue)
                self.dialogueNode.pan = 0
                guard self.schedule(decoded.buffer,
                                    on: self.dialogueNode) else {
                    self.status = "Audio: Dialog nicht abspielbar"
                    return
                }
                // Duck music under dialogue, restore after.
                self.musicDucked = true
                self.applyCategoryVolumes()
                self.dialogueNode.play()
                self.status =
                    "Audio: Dialog läuft (\(decoded.cues.count) Cues)"
                for (index, cue) in decoded.cues.enumerated() {
                    let work = DispatchWorkItem { [weak self] in
                        guard let self else { return }
                        self.dialogueCueIndex = index
                        self.dialogueCueLabel = cue.label
                        onCue?(index, cue.label)
                    }
                    self.dialogueCueWork.append(work)
                    DispatchQueue.main.asyncAfter(
                        deadline: .now() + Double(cue.seconds),
                        execute: work)
                }
                let duration = Double(decoded.buffer.frameLength) /
                    decoded.buffer.format.sampleRate
                let finish = DispatchWorkItem { [weak self] in
                    self?.musicDucked = false
                    self?.applyCategoryVolumes()
                    self?.dialogueCueIndex = -1
                    self?.dialogueCueLabel = ""
                }
                self.dialogueCueWork.append(finish)
                DispatchQueue.main.asyncAfter(
                    deadline: .now() + duration, execute: finish)
            }
        }
    }

    func stopDialogue() {
        dialogueGeneration += 1
        for work in dialogueCueWork { work.cancel() }
        dialogueCueWork.removeAll()
        dialogueNode.stop()
        dialogueCueIndex = -1
        dialogueCueLabel = ""
        if musicDucked {
            musicDucked = false
            applyCategoryVolumes()
        }
    }

    private struct DecodedStream {
        let buffer: AVAudioPCMBuffer
        let cues: [(seconds: Float, label: String)]
    }

    /// Pure background decode (no shared mutable state).
    private nonisolated static func decodeStream(
        folderURL: URL, pckName: String,
        streamId: UInt32) -> DecodedStream? {
        let fm = FileManager.default
        guard let enumerator = fm.enumerator(
            at: folderURL, includingPropertiesForKeys: nil) else {
            return nil
        }
        var pck: URL?
        for case let url as URL in enumerator
        where url.lastPathComponent.lowercased() == pckName {
            pck = url
            break
        }
        guard let pck,
              let handle = try? FileHandle(forReadingFrom: pck) else {
            return nil
        }
        defer { try? handle.close() }
        guard let header = try? handle.read(
                upToCount: 8 * 1024 * 1024),
              !header.isEmpty else { return nil }
        var offset: UInt32 = 0
        var size: UInt32 = 0
        let found = header.withUnsafeBytes { raw in
            sdieWwisePckFind(
                raw.baseAddress?.assumingMemoryBound(to: UInt8.self),
                raw.count, streamId, &offset, &size)
        }
        guard found == 1, size > 0, size < 64 * 1024 * 1024 else {
            return nil
        }
        try? handle.seek(toOffset: UInt64(offset))
        guard let wem = try? handle.read(upToCount: Int(size)),
              wem.count == Int(size) else { return nil }
        // Cue times + speaker labels from the WEM cue chunk.
        var cues: [(seconds: Float, label: String)] = []
        var times = [Float](repeating: 0, count: 256)
        let cueCount = wem.withUnsafeBytes { raw in
            sdieWemCueTimes(
                raw.baseAddress?.assumingMemoryBound(to: UInt8.self),
                raw.count, &times, 256)
        }
        if cueCount > 0 {
            for index in 0..<min(Int(cueCount), 256) {
                let label = wem.withUnsafeBytes { raw -> String in
                    guard let pointer = sdieWemCueLabel(
                        raw.baseAddress?
                            .assumingMemoryBound(to: UInt8.self),
                        raw.count, Int32(index)) else { return "" }
                    return String(cString: pointer)
                }
                cues.append((times[index], label))
            }
        }
        guard let buffer = decodeWemBuffer(wem) else { return nil }
        return DecodedStream(buffer: buffer, cues: cues)
    }

    private nonisolated static func decodeWemBuffer(
        _ wem: Data) -> AVAudioPCMBuffer? {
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
              rate >= 8000, rate <= 192000 else { return nil }
        defer { sdieAudioFree(samples) }
        guard let format = AVAudioFormat(
                standardFormatWithSampleRate: Double(rate),
                channels: 2),
              let buffer = AVAudioPCMBuffer(
                pcmFormat: format,
                frameCapacity: AVAudioFrameCount(frames)),
              let left = buffer.floatChannelData?[0],
              let right = buffer.floatChannelData?[1] else {
            return nil
        }
        buffer.frameLength = AVAudioFrameCount(frames)
        var interleaved = [Float](repeating: 0, count: frames * 2)
        let written = interleaved.withUnsafeMutableBufferPointer {
            out in
            sdieAudioDownmixStereo(samples, frames, channels,
                                   out.baseAddress)
        }
        guard written == frames else { return nil }
        for frame in 0..<frames {
            left[frame] = interleaved[frame * 2]
            right[frame] = interleaved[frame * 2 + 1]
        }
        return buffer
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
        guard count > 0 else {
            status = "Audio: Motor-Event \(name) ohne Sound"
            return
        }
        // Loop every blend layer (capped at the pool), each at
        // reduced volume so the stack does not clip. The
        // original crossfades layers by RPM via RTPC curves
        // that are not decoded yet; pitch/volume follow speed.
        var startedLayers = 0
        for layer in engineLayers { layer.node.stop() }
        for i in 0..<min(Int(count), engineLayers.count) {
            guard let buffer = bufferForEventSound(
                    mediaId: mediaIds[i], streamType: streamTypes[i],
                    bankId: bankIds[i], offsetInBank: offsets[i],
                    mediaSize: sizes[i]) else { continue }
            let layer = engineLayers[startedLayers]
            guard schedule(buffer, on: layer.node, loops: true)
            else { continue }
            layer.pitch.rate = 0.8
            engineLayerDivisor =
                Float(max(1, min(Int(count), 4)))
            layer.node.volume = engineBaseVolume *
                gain(for: .sfx) / engineLayerDivisor
            layer.node.play()
            startedLayers += 1
        }
        guard startedLayers > 0 else {
            status = "Audio: Motor-Event \(name) nicht dekodierbar"
            return
        }
        engineRunning = true
        engineSpeed = -1
        status = "Audio: Motor läuft (\(name), \(startedLayers) Layer)"
    }

    func updateEngine(speedMetersPerSecond speed: Float) {
        guard engineRunning, abs(speed - engineSpeed) > 1.5 else {
            return
        }
        engineSpeed = speed
        let t = min(abs(speed) / 28, 1)
        engineBaseVolume = 0.35 + t * 0.4
        for layer in engineLayers {
            layer.pitch.rate = 0.8 + t * 1.1
        }
        applyCategoryVolumes()
    }

    func stopEngineLoop() {
        for layer in engineLayers { layer.node.stop() }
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

    /// Menu music = the verified PLAY_MUS_FE_LIC event (the old
    /// fixed media-id demo stream is gone).
    func playMusic() { startMenuMusic() }

    func stopAll() {
        musicNode.stop()
        sfxNode.stop()
        stopDialogue()
        stopEngineLoop()
        for node in eventNodes + longFormNodes { node.stop() }
        nodeEventName.removeAll()
        activeLongForm.removeAll()
        status = "Audio: gestoppt"
    }
}

import SwiftUI

@_silgen_name("sdie_engine_name")
private func sdieEngineName() -> UnsafePointer<CChar>

@_silgen_name("sdie_engine_version")
private func sdieEngineVersion() -> UnsafePointer<CChar>

@_silgen_name("sdie_milestone_name")
private func sdieMilestoneName() -> UnsafePointer<CChar>

// German localization bridge (Localization.cpp): table is loaded by
// the game coordinator from the user's UI.big german_* chunks.
// Keys below are verified against german_Front-End in Burhan's
// UI.big; fallbacks are the exact original German strings, used
// until the table is loaded (e.g. during the first scan).
@_silgen_name("sdie_loc_lookup")
private func sdieLocLookup(_ key: UInt32,
                           _ buffer: UnsafeMutablePointer<CChar>?,
                           _ capacity: Int32) -> Int32

// Campaign intro catalog bridge (CampaignIntro.cpp): counts of
// the extracted M_STARTER->M_NMC sequence. Catalog only; the
// intro is not playable gameplay yet (docs/CAMPAIGN-INTRO.md).
@_silgen_name("sdie_intro_mission_count")
private func sdieIntroMissionCount() -> Int32
@_silgen_name("sdie_intro_nis_count")
private func sdieIntroNisCount() -> Int32
@_silgen_name("sdie_intro_validate")
private func sdieIntroValidate() -> Int32

// Teil C bridges: story save/availability/objectives, intro
// slice sequencer + per-component status, minimap transform.
// All rules live in core (host-tested); Swift only displays.
@_silgen_name("sdie_story_mission_count")
private func sdieStoryMissionCount() -> Int32
@_silgen_name("sdie_story_mission_id")
private func sdieStoryMissionId(_ index: Int32,
                                _ buffer: UnsafeMutablePointer<CChar>?,
                                _ capacity: Int32) -> Int32
@_silgen_name("sdie_story_chain_rank")
private func sdieStoryChainRank(_ index: Int32) -> Int32
@_silgen_name("sdie_story_gameslice_id")
private func sdieStoryGamesliceId(
    _ index: Int32) -> UnsafePointer<CChar>?
@_silgen_name("sdie_story_title_key")
private func sdieStoryTitleKey(_ index: Int32) -> UInt32
@_silgen_name("sdie_story_step_objective_key")
private func sdieStoryStepObjectiveKey(_ mission: Int32,
                                       _ step: Int32) -> UInt32
@_silgen_name("sdie_story_script_step")
private func sdieStoryScriptStep(
    _ mission: Int32, _ step: Int32,
    _ out: UnsafeMutablePointer<Float>?) -> Int32
@_silgen_name("sdie_story_save_new")
private func sdieStorySaveNew(_ out: UnsafeMutablePointer<UInt8>?,
                              _ capacity: Int32) -> Int32
@_silgen_name("sdie_story_save_validate")
private func sdieStorySaveValidate(
    _ data: UnsafePointer<UInt8>?, _ size: Int32) -> Int32
@_silgen_name("sdie_story_save_field")
private func sdieStorySaveField(_ data: UnsafePointer<UInt8>?,
                                _ size: Int32, _ field: Int32) -> Int32
@_silgen_name("sdie_story_save_with_intro_mask")
private func sdieStorySaveWithIntroMask(
    _ data: UnsafePointer<UInt8>?, _ size: Int32, _ mask: UInt32,
    _ out: UnsafeMutablePointer<UInt8>?, _ capacity: Int32) -> Int32
@_silgen_name("sdie_story_is_available")
private func sdieStoryIsAvailable(_ completedMask: UInt32,
                                  _ introMask: UInt32,
                                  _ mission: Int32) -> Int32
@_silgen_name("sdie_intro_slice_count")
private func sdieIntroSliceCount() -> Int32
@_silgen_name("sdie_intro_slice_mission")
private func sdieIntroSliceMission(
    _ index: Int32) -> UnsafePointer<CChar>?
@_silgen_name("sdie_intro_slice_name")
private func sdieIntroSliceName(
    _ index: Int32) -> UnsafePointer<CChar>?
@_silgen_name("sdie_intro_mask_for_slice")
private func sdieIntroMaskForSlice(_ index: Int32) -> UInt32
@_silgen_name("sdie_intro_status_count")
private func sdieIntroStatusCount() -> Int32
@_silgen_name("sdie_intro_status_name")
private func sdieIntroStatusName(
    _ index: Int32) -> UnsafePointer<CChar>?
@_silgen_name("sdie_intro_status_flags")
private func sdieIntroStatusFlags(_ index: Int32) -> UInt32
@_silgen_name("sdie_intro_status_gap")
private func sdieIntroStatusGap(
    _ index: Int32) -> UnsafePointer<CChar>?
@_silgen_name("sdie_minimap_pixel")
private func sdieMinimapPixel(_ gameX: Float, _ gameY: Float,
                              _ out: UnsafeMutablePointer<Float>?)

// GFx translator bridge (GfxMovie.cpp): evaluates the named
// instance in the original movie's display list and returns
// [tx, ty, boundsXmin, boundsYmin, boundsXmax, boundsYmax,
// alpha, hasBounds] in stage points (1280x720). HUD layout
// anchors come from Burhan's Hud movie, not SwiftUI guesses.
@_silgen_name("sdie_gfx_anchor")
private func sdieGfxAnchor(_ chunk: UnsafePointer<UInt8>?,
                           _ size: Int,
                           _ instanceName: UnsafePointer<CChar>?,
                           _ out: UnsafeMutablePointer<Float>?) -> Int32
// CampaignRuntime bridge (diagnostic): objectives with a real
// XML indicator, string-identified intro anchors, NIS scenes
// with a camera clip. Counts only -- gameplay wiring (spawn/
// trigger/NIS playback) is still OPEN, see
// docs/FINAL-RESET-CAMPAIGN.md.
@_silgen_name("sdie_campaign_reach_indicator_count")
private func sdieCampaignReachIndicatorCount() -> Int32
@_silgen_name("sdie_campaign_anchor_count")
private func sdieCampaignAnchorCount() -> Int32
@_silgen_name("sdie_campaign_nis_camera_count")
private func sdieCampaignNisCameraCount() -> Int32

private func locDE(_ key: UInt32, _ fallback: String) -> String {
    var buffer = [CChar](repeating: 0, count: 1024)
    let length = sdieLocLookup(key, &buffer, Int32(buffer.count))
    guard length > 0 else { return fallback }
    return String(cString: buffer)
}

/// Original UI (2.3): loading screen, main menu, pause menu, HUD
/// and minimap built from the real Scaleform-era textures in the
/// user's UI.big (Loading/MainMenu/PauseMenu/Hud CFX movies,
/// offline-verified: LOADING_BACKGROUND_01, SD_LOGO, CCHAR_*,
/// BACKING_9SLICE_SLOT*, HUD_METER*, HUD_REGION_*, ICON_PAUSE_*,
/// MMAP_CHIP_* tiles). No proprietary asset ships in the repo;
/// every image is decoded at runtime from the user's own files
/// and cached (GameDataImport UITextureCacheBox + uiImages here).
struct ContentView: View {
    @StateObject private var gameDataImporter = GameDataImportModel()
    @StateObject private var input = PlayableInputModel()
    @StateObject private var gameAudio = GameAudioPlayer.shared
    @State private var isGameDataPanelVisible = false
    @State private var isTextureGalleryVisible = false
    @State private var lastCameraDrag: CGSize?
    /// Decoded UI textures by name, built once (never per frame).
    @State private var uiImages: [String: UIImage] = [:]
    /// Original GFx anchors by "Movie/instance" (stage points,
    /// see sdie_gfx_anchor), filled once the Hud/MainMenu/
    /// PauseMenu chunks are extracted. Empty until then; the
    /// HUD falls back to its previous sizes, never to invented
    /// "original" numbers.
    @State private var gfxAnchors: [String: [Float]] = [:]
    @State private var uiLoadRequested: Set<String> = []
    @State private var showMainMenu = true
    @State private var menuPanel = ""
    /// Debug overlay lives only in the dev menu (5 taps on
    /// the version line in the main menu), never in the
    /// normal options or the in-game HUD.
    @State private var showDevMenu = false
    @State private var devTapCount = 0
    @State private var showMap = false
    @State private var showHUDEditor = false
    @State private var regionFlashUntil = Date.distantPast
    @State private var loadingSpin = false
    /// Original flow: loading -> START DRÜCKEN -> main menu
    /// (fe_press_start_loop.bik has no decoder yet, so the
    /// artwork + original string stand in; see dev status).
    @State private var showPressStart = true
    @State private var confirmNewGame = false
    @State private var pressedSlot = ""
    /// Persisted story save blob (core v2 format, 64 bytes).
    /// WEITERSPIELEN/SPIEL LADEN exist only with a real save;
    /// before Teil C continue was always offered with no save
    /// behind it.
    @State private var saveData: Data?
    @State private var saveDate: Date?
    @State private var introSlice = 0
    @State private var subtitlesEnabled =
        UserDefaults.standard.object(forKey: "sd.ui.subtitles")
            as? Bool ?? true
    /// Player waypoint on the big map (game coordinates).
    @State private var waypointGamePosition: SIMD2<Float>?

    private var engineVersion: String {
        String(cString: sdieEngineVersion())
    }

    private var milestoneName: String {
        String(cString: sdieMilestoneName())
    }

    private var buildNumber: String {
        Bundle.main.object(forInfoDictionaryKey: "CFBundleVersion") as? String ?? "unknown"
    }

    private var isLoading: Bool {
        gameDataImporter.extractionStats.realMeshes.isEmpty &&
            (gameDataImporter.isScanning || gameDataImporter.result == nil)
    }

    /// Full-screen overlays pause gameplay update: the world
    /// (NPCs, traffic, story timers) must not run on behind
    /// the map, HUD editor, dev menu or main menu. Rendering
    /// continues so the frozen scene stays visible.
    private func syncOverlayPause() {
        input.isOverlayPaused = isLoading || showPressStart ||
            showMainMenu || showMap || showDevMenu ||
            showHUDEditor || isTextureGalleryVisible ||
            isGameDataPanelVisible
    }

    // Body is split into small sub-expressions: one long
    // modifier chain made the Swift type checker time out
    // ("unable to type-check this expression in reasonable
    // time", ContentView:270). Each helper below applies only
    // a few modifiers, so every expression stays cheap.
    var body: some View {
        chromeModifiers(
            dataObservers(
                overlayObservers(
                    startupModifiers(rootStack))))
    }

    private var rootStack: some View {
        ZStack {
            PlayableGameView(textures: gameDataImporter.realTextures,
                             meshes: gameDataImporter.extractionStats.realMeshes,
                             scenes: gameDataImporter.extractionStats.scenes,
                             skeletonChunk: gameDataImporter.extractionStats.skeletonChunk,
                             femaleSkeletonChunk: gameDataImporter.extractionStats.femaleSkeletonChunk,
                             animationChunks: gameDataImporter.extractionStats.animationChunks,
                             roadChunk: gameDataImporter.extractionStats.roadChunk,
                             vehicleDataPayload: gameDataImporter.extractionStats.vehicleDataPayload,
                             localizedChunks: gameDataImporter.extractionStats.localizedChunks,
                             catalog: gameDataImporter.extractionStats.cityCatalog,
                             cityStreamer: gameDataImporter.makeCityStreamer(),
                             input: input)
                .ignoresSafeArea()
                // Simultaneous: a second finger drags the camera
                // while FIRE/stick stay held (adaptive HUD).
                .simultaneousGesture(cameraDragGesture)

            if !isLoading && !showMainMenu && !input.isPaused {
                gameHUD
                AdaptiveTouchHUD(input: input,
                                 editorVisible: $showHUDEditor)
            }

            if gameDataImporter.isScanning && !isLoading && !showMainMenu {
                rescanPill
            }

            if isLoading {
                loadingScreen
            } else if showPressStart {
                pressStartScreen
            } else if showMainMenu {
                mainMenu
            } else if input.isPaused {
                pauseMenu
            }

            if showMap && !isLoading {
                bigMap
            }
            if isTextureGalleryVisible {
                textureGallery
            }
            if showDevMenu {
                devMenu
            }
            if isGameDataPanelVisible {
                HStack {
                    Spacer()
                    GameDataImportPanel(
                        model: gameDataImporter,
                        isVisible: $isGameDataPanelVisible)
                }
            }
        }
    }

    private func startupModifiers<Content: View>(
        _ content: Content
    ) -> some View {
        content
            .task {
                syncOverlayPause()
                gameDataImporter.startAutomaticallyIfNeeded()
                loadGfxAnchors()
                loadCoreUITextures()
                loadStorySave()
                gameAudio.attach(
                    folderURL: gameDataImporter.resolveGameFolderURL())
            }
            .onChange(of: showMainMenu) { _, _ in syncOverlayPause() }
            .onChange(of: showPressStart) { _, _ in syncOverlayPause() }
            .onChange(of: showMap) { _, _ in syncOverlayPause() }
    }

    private func overlayObservers<Content: View>(
        _ content: Content
    ) -> some View {
        content
            .onChange(of: showDevMenu) { _, _ in syncOverlayPause() }
            .onChange(of: showHUDEditor) { _, _ in syncOverlayPause() }
            .onChange(of: isTextureGalleryVisible) { _, _ in
                syncOverlayPause()
            }
            .onChange(of: isGameDataPanelVisible) { _, _ in
                syncOverlayPause()
            }
            .onChange(of: isLoading) { _, loading in
                syncOverlayPause()
                if loading {
                    gameAudio.playLongForm(.loadingLoop)
                } else {
                    gameAudio.stopLongForm(.loadingLoop)
                }
            }
            .onChange(of: input.isPaused) { _, paused in
                // Original pause music event (Play_mus_pause).
                if paused && !showMainMenu {
                    gameAudio.playLongForm(.pauseMusic)
                } else {
                    gameAudio.stopLongForm(.pauseMusic)
                }
            }
    }

    private func dataObservers<Content: View>(
        _ content: Content
    ) -> some View {
        content
            .confirmationDialog(
                locDE(0xB4321952,
                      "Wenn Sie ein neues Spiel starten, wird die Speicherdatei der Automatischen Speicherung überschrieben. Fortfahren?"),
                isPresented: $confirmNewGame,
                titleVisibility: .visible) {
                Button(locDE(0xD1D8801D, "Neues Spiel"),
                       role: .destructive) { startNewGame() }
                Button(locDE(0x75D554FE, "ZURÜCK"), role: .cancel) {}
            }
            .onChange(of: gameDataImporter.extractionStats.gfxChunks.count) { _, _ in
                loadGfxAnchors()
            }
            .onChange(of: gameDataImporter.extractionStats.uiTextureEntryByName.count) { _, _ in
                loadCoreUITextures()
                loadMinimapTiles()
                // 2.5.0: gameplay audio hooks need the folder attached
                // before the first punch/footstep, not just on menu taps.
                gameAudio.attach(
                    folderURL: gameDataImporter.resolveGameFolderURL())
            }
    }

    private func chromeModifiers<Content: View>(
        _ content: Content
    ) -> some View {
        content
            .onChange(of: gameDataImporter.scanStage) { _, _ in
                // The loading artwork can only decode once UI.big has
                // been catalogued mid-scan; retry on every stage change
                // so the loading screen gains the real background as
                // early as possible instead of staying on the gradient.
                if uiImages["LOADING_BACKGROUND_01"] == nil ||
                    uiImages["SD_LOGO"] == nil {
                    loadCoreUITextures()
                }
            }
            .onChange(of: input.districtName) { _, _ in
                regionFlashUntil = Date().addingTimeInterval(3.5)
                // Expire deterministically: Date() in the view body
                // never re-evaluates on its own, so the plate used
                // to stick (or never appear) unpredictably.
                Task { @MainActor in
                    try? await Task.sleep(nanoseconds: 3_600_000_000)
                    if Date() >= regionFlashUntil {
                        regionFlashUntil = .distantPast
                    }
                }
                loadUITextures([regionTextureName])
            }
            .statusBarHidden(true)
            .persistentSystemOverlays(.hidden)
    }

    // MARK: - Original GFx anchors (Hud/MainMenu/PauseMenu)

    private func loadGfxAnchors() {
        let wanted: [(String, String)] = [
            ("Hud", "mcOuterRing"), ("Hud", "circle_mask"),
            ("Hud", "mc_Money"), ("Hud", "mc_HealthBar"),
            ("Hud", "mcHeatMeter"), ("Hud", "mc_regionIndicator"),
            ("Hud", "mc_Reticle"),
            ("MainMenu", "mc_header"), ("MainMenu", "mc_cchar"),
            ("PauseMenu", "mc_header"), ("PauseMenu", "mc_cchar"),
            ("Loading", "tf_hintBody"),
        ]
        var anchors: [String: [Float]] = [:]
        for (movie, instance) in wanted {
            guard let chunk =
                    gameDataImporter.extractionStats.gfxChunks[movie]
            else { continue }
            var out = [Float](repeating: 0, count: 8)
            let status = chunk.withUnsafeBytes { buffer in
                instance.withCString { name in
                    sdieGfxAnchor(
                        buffer.baseAddress?
                            .assumingMemoryBound(to: UInt8.self),
                        chunk.count, name, &out)
                }
            }
            if status == 1 {
                anchors["\(movie)/\(instance)"] = out
            }
        }
        if !anchors.isEmpty {
            gfxAnchors = anchors
        }
    }

    /// Minimap mask diameter in screen points from the
    /// original Hud movie: circle_mask bounds are 139 pt on
    /// the 720 pt stage (offline-verified), the outer ring
    /// 256 pt. Falls back to the previous 196 sizing until
    /// the Hud chunk is extracted.
    private var minimapMaskDiameter: CGFloat {
        let screenHeight = min(UIScreen.main.bounds.width,
                               UIScreen.main.bounds.height)
        guard let mask = gfxAnchors["Hud/circle_mask"],
              mask[7] > 0, mask[4] > mask[2] else { return 196 }
        return CGFloat(mask[4] - mask[2]) / 720 * screenHeight
    }

    private var minimapRingDiameter: CGFloat {
        let screenHeight = min(UIScreen.main.bounds.width,
                               UIScreen.main.bounds.height)
        guard let ring = gfxAnchors["Hud/mcOuterRing"],
              ring[7] > 0, ring[4] > ring[2] else {
            return minimapMaskDiameter
        }
        return CGFloat(ring[4] - ring[2]) / 720 * screenHeight
    }

    // MARK: - UI texture loading (cached, background decode)

    private func loadCoreUITextures() {
        loadUITextures([
            "LOADING_BACKGROUND_01", "SD_LOGO", "ICON_LOADING",
            "CCHAR_MAINMENU", "CCHAR_PAUSED",
            "BACKING_9SLICE_SLOTWIDE", "BACKING_9SLICE_SLOTEXTRAWIDE",
            "HUD_MINIMAP_OUTER_RING", "ICON_NORTH",
            "HUD_METERFILL", "HUD_METERSTROKE", "HUD_METERTATTOO",
            // Only textures the UI actually draws (fake-UI
            // pass): no money/objective/heat icons while those
            // systems are not runtime-capable.
            "ICON_GLOBAL_MINIMAP_SECONDARYMARKER",
            "MG_PLAYER_ARROW",
            "PAUSE_LOGO_POLICE_BLUR",
            regionTextureName,
        ])
        loadMinimapTiles()
    }

    private func loadUITextures(_ names: [String]) {
        let missing = names.filter {
            uiImages[$0] == nil && !uiLoadRequested.contains($0)
        }
        guard !missing.isEmpty,
              let decoder = gameDataImporter.makeUITextureDecoder()
        else { return }
        for name in missing { uiLoadRequested.insert(name) }
        DispatchQueue.global(qos: .utility).async {
            var decoded: [String: UIImage] = [:]
            for name in missing {
                if let texture = decoder(name),
                   let image = Self.makeUIImage(texture) {
                    decoded[name] = image
                }
            }
            DispatchQueue.main.async {
                for (name, image) in decoded { uiImages[name] = image }
                // Allow a retry for names that failed (decoder may
                // not have known the entry yet on first scan).
                for name in missing where decoded[name] == nil {
                    uiLoadRequested.remove(name)
                }
            }
        }
    }

    private static func makeUIImage(_ texture: RealTexturePreview) -> UIImage? {
        guard texture.width > 0, texture.height > 0,
              texture.width <= 8192, texture.height <= 8192,
              let rgba = texture.rgbaData,
              rgba.count == texture.width * texture.height * 4,
              let provider = CGDataProvider(data: rgba as CFData),
              let image = CGImage(
                width: texture.width, height: texture.height,
                bitsPerComponent: 8, bitsPerPixel: 32,
                bytesPerRow: texture.width * 4,
                space: CGColorSpaceCreateDeviceRGB(),
                bitmapInfo: CGBitmapInfo(rawValue:
                    CGImageAlphaInfo.last.rawValue), // straight alpha
                provider: provider, decode: nil,
                shouldInterpolate: false, intent: .defaultIntent)
        else { return nil }
        return UIImage(cgImage: image)
    }

    private func uiImage(_ name: String) -> Image? {
        uiImages[name].map { Image(uiImage: $0) }
    }


    // MARK: - Story save (Teil C)

    private func loadStorySave() {
        let defaults = UserDefaults.standard
        if let data = defaults.data(forKey: "sd.story.save.v2"),
           data.count == 64,
           data.withUnsafeBytes({ raw in
               sdieStorySaveValidate(
                   raw.baseAddress?
                       .assumingMemoryBound(to: UInt8.self),
                   Int32(data.count))
           }) == 1 {
            saveData = data
            saveDate = defaults.object(forKey: "sd.story.save.date")
                as? Date
        } else {
            saveData = nil
            saveDate = nil
        }
        introSlice = defaults.integer(forKey: "sd.story.slice")
    }

    private func persistStorySave() {
        let defaults = UserDefaults.standard
        if let saveData {
            defaults.set(saveData, forKey: "sd.story.save.v2")
            defaults.set(Date(), forKey: "sd.story.save.date")
            saveDate = Date()
        } else {
            defaults.removeObject(forKey: "sd.story.save.v2")
            defaults.removeObject(forKey: "sd.story.save.date")
            saveDate = nil
        }
        defaults.set(introSlice, forKey: "sd.story.slice")
    }

    /// Save fields: 0 completed, 1 activeMission, 2 activeStep,
    /// 3 activeCounter, 4 cash, 5 triadXp, 6 copXp, 7 faceXp,
    /// 8 introMask (core bridge).
    private func saveField(_ field: Int32) -> Int {
        guard let saveData else { return 0 }
        return Int(saveData.withUnsafeBytes { raw in
            sdieStorySaveField(
                raw.baseAddress?.assumingMemoryBound(to: UInt8.self),
                Int32(saveData.count), field)
        })
    }

    private var hasSave: Bool { saveData != nil }
    private var introDone: Bool {
        saveField(8) == 0b111
    }

    private func missionId(_ index: Int) -> String {
        var buffer = [CChar](repeating: 0, count: 64)
        _ = sdieStoryMissionId(Int32(index), &buffer, 64)
        return String(cString: buffer)
    }

    private func missionTitle(_ index: Int) -> String {
        locDE(sdieStoryTitleKey(Int32(index)), missionId(index))
    }

    /// Objective text only for a genuinely active mission step
    /// after the intro. The intro slices have no runtime-capable
    /// gameplay yet (spawn/objectives/triggers OPEN), so showing
    /// the mission title ("Willkommen in Hongkong") or a follow
    /// objective in the HUD claimed a mission state that does
    /// not exist -- removed (fake-UI pass). Script-step markers
    /// are engine placeholders (NIS centres, invented radii,
    /// StoryMissions.cpp), so no marker/distance/arrow is shown
    /// for them either; only a player-set map waypoint blips.
    private var storyObjectiveText: String {
        guard hasSave, introDone else { return "" }
        let active = saveField(1)
        guard active >= 0 else { return "" }
        let key = sdieStoryStepObjectiveKey(
            Int32(active), Int32(saveField(2)))
        return key != 0 ? locDE(key, missionTitle(active)) : ""
    }

    private func startNewGame() {
        var blob = [UInt8](repeating: 0, count: 64)
        guard sdieStorySaveNew(&blob, 64) == 1 else { return }
        saveData = Data(blob)
        introSlice = 0
        persistStorySave()
        enterGame()
    }

    private func enterGame() {
        gameAudio.playUiAccept()
        gameAudio.stopMenuMusic()
        gameAudio.startCityAmbient()
        input.storyPressed = false
        showMainMenu = false
        showPressStart = false
    }

    /// Dev-only intro progress (real gameplay wiring is in
    /// PlayableGameView): advances the slice and writes the
    /// intro mask into the save through core validation.
    private func devAdvanceIntroSlice() {
        guard hasSave else { return }
        introSlice = min(introSlice + 1,
                         Int(sdieIntroSliceCount()) - 1)
        let mask = sdieIntroMaskForSlice(Int32(introSlice))
        if let saveData {
            var out = [UInt8](repeating: 0, count: 64)
            let ok = saveData.withUnsafeBytes { raw in
                sdieStorySaveWithIntroMask(
                    raw.baseAddress?
                        .assumingMemoryBound(to: UInt8.self),
                    Int32(saveData.count), mask, &out, 64)
            }
            if ok == 1 { self.saveData = Data(out) }
        }
        persistStorySave()
    }

    // MARK: - Press start

    private var pressStartScreen: some View {
        ZStack {
            Image("SleepingDogsCover")
                .resizable()
                .scaledToFill()
                .ignoresSafeArea()
            Color.black.opacity(0.35).ignoresSafeArea()
            VStack(spacing: 24) {
                Spacer()
                Text(locDE(0x6809FBC9, "START DRÜCKEN"))
                    .font(.system(size: 30, weight: .heavy))
                    .foregroundStyle(.white)
                    .shadow(color: .black, radius: 6, y: 2)
                    .padding(.horizontal, 36)
                    .padding(.vertical, 14)
                    .background(Capsule()
                        .fill(Color.black.opacity(0.55)))
                Spacer().frame(height: 60)
            }
        }
        .contentShape(Rectangle())
        .onTapGesture {
            showPressStart = false
            showMainMenu = true
            gameAudio.attach(
                folderURL: gameDataImporter.resolveGameFolderURL())
            gameAudio.startMenuMusic()
            gameAudio.playUiAccept()
        }
    }

    // MARK: - Loading screen (Loading CFX: background + hint + icon)

    /// Verified german_Front-End loading tips (key, original text).
    private static let loadingTips: [(UInt32, String)] = [
        (0x1DA85A0A, "Finden Sie überall in der Welt Gesundheitsschreine. Jeweils 5 gefundene Gesundheitsschreine erhöhen Ihre maximale Gesundheit."),
        (0x14A4F242, "Blockt leichte Angriffe automatisch. Funktioniert nicht bei schweren und nicht blockbaren Angriffen. Letztere können nur gekontert werden."),
        (0x51EBD1A6, "Kontert jeden Angriff, der den Spieler während der Konterbereit-Animation trifft."),
        (0x005220EA, "Sprinten Sie mit einem gepackten Ziel. Kann Umgebungsangriffe auslösen."),
        (0xF46A5CA2, "Triaden-Upgrades erhalten Sie durch die Erhöhung Ihrer Triadenstufe. Upgrades enthalten neue Angriffe und Boni."),
        (0x1F5D45CA, "Erhalten Sie 10 % auf Ihre Gesamtgesundheit für je 5 Schreine, an denen Sie beten."),
    ]

    /// Player-facing loading stage. The raw scanStage/status
    /// strings are developer diagnostics (English, file names)
    /// and must never reach the loading screen (2.4 feedback).
    private var loadingStageText: String {
        let stage = gameDataImporter.scanStage
        if !gameDataImporter.isScanning && gameDataImporter.result == nil {
            return "Spieldaten werden gesucht …"
        }
        if stage.contains("complete") { return "Fertig" }
        if stage.contains("Cancell") { return "Wird abgebrochen …" }
        if stage.contains("Extracting") {
            return "Hong Kong wird aufgebaut …"
        }
        if stage.contains("Stadt-Katalog") {
            return "Die Stadt wird geladen …"
        }
        if stage.contains("Reading") || stage.contains("Starting") {
            return "Spieldateien werden gelesen …"
        }
        return "Hong Kong wird geladen …"
    }

    private var loadingScreen: some View {
        // One tip at a time, swapped every 6 s. No animation on
        // the text itself: animating a Text content change
        // crossfades old and new strings on top of each other
        // (the doubled, overlapping tip in Burhan's 2.4 shots).
        TimelineView(.periodic(from: .now, by: 6)) { context in
            let tipIndex = Int(context.date.timeIntervalSince1970 / 6)
                % Self.loadingTips.count
            let tip = Self.loadingTips[tipIndex]
            GeometryReader { geo in
                let width = geo.size.width
                let height = geo.size.height
                let margin = min(48, max(24, width * 0.045))
                let percent = Int((min(1, max(0,
                    gameDataImporter.scanProgress)) * 100).rounded())
                ZStack {
                    // Real LOADING_BACKGROUND_01 artwork as soon as
                    // UI.big is decoded; until then a dark Hong
                    // Kong gradient + logo, never a black screen.
                    artworkBackground(blur: 0, darken: 0.12)
                    VStack(alignment: .leading, spacing: 0) {
                        HStack(alignment: .top) {
                            logoView(width: min(320, width * 0.30, height * 0.42),
                                     alignment: .leading)
                            Spacer()
                            if let icon = uiImage("ICON_LOADING") {
                                icon.resizable().scaledToFit()
                                    .frame(width: 52, height: 52)
                                    .rotationEffect(.degrees(
                                        loadingSpin ? 360 : 0))
                                    .animation(.linear(duration: 1.2)
                                        .repeatForever(
                                            autoreverses: false),
                                               value: loadingSpin)
                                    .onAppear { loadingSpin = true }
                            } else {
                                ProgressView().tint(.orange)
                                    .scaleEffect(1.4)
                            }
                        }
                        Spacer()
                        Text(locDE(0x4A0C6A1D, "TIPPS"))
                            .font(.headline)
                            .foregroundStyle(Color.orange)
                            .shadow(color: .black, radius: 4)
                        Text(locDE(tip.0, tip.1))
                            .font(.title3)
                            .foregroundStyle(.white)
                            .shadow(color: .black, radius: 4)
                            .lineLimit(3)
                            .fixedSize(horizontal: false,
                                       vertical: true)
                            .frame(maxWidth: min(720,
                                                 width - margin * 2),
                                   minHeight: 72,
                                   alignment: .topLeading)
                            .padding(.top, 6)
                            .id(tipIndex)
                            .transaction { $0.animation = nil }
                        HStack(alignment: .firstTextBaseline,
                               spacing: 14) {
                            Text(locDE(0xC8821675, "WIRD GELADEN ..."))
                                .font(.headline)
                                .foregroundStyle(.white)
                                .shadow(color: .black, radius: 4)
                            Text("\(percent) %")
                                .font(.title2.bold())
                                .foregroundStyle(Color.orange)
                                .shadow(color: .black, radius: 4)
                            Text(loadingStageText)
                                .font(.subheadline)
                                .foregroundStyle(.white.opacity(0.9))
                                .shadow(color: .black, radius: 4)
                                .lineLimit(1)
                        }
                        .padding(.top, height < 500 ? 10 : 20)
                        ZStack(alignment: .leading) {
                            Capsule().fill(.white.opacity(0.25))
                            Capsule().fill(Color.orange)
                                .frame(width: max(10,
                                    (width - margin * 2) *
                                    min(1, max(0.02,
                                        gameDataImporter
                                            .scanProgress))))
                        }
                        .frame(width: width - margin * 2, height: 10)
                        .padding(.top, 10)
                        if gameDataImporter.isScanning {
                            Button("Abbrechen und ohne Spieldaten spielen") {
                                gameDataImporter.cancelScan()
                            }
                            .font(.subheadline.bold())
                            .padding(.horizontal, 16)
                            .padding(.vertical, 9)
                            .background(.red.opacity(0.85),
                                        in: Capsule())
                            .foregroundStyle(.white)
                            .padding(.top, 16)
                        } else if gameDataImporter.result == nil {
                            HStack(spacing: 14) {
                                Text("Keine Spieldaten gefunden. Wähle deinen Sleeping-Dogs-Ordner aus, damit Hong Kong geladen werden kann.")
                                    .font(.subheadline)
                                    .foregroundStyle(.white)
                                    .shadow(color: .black, radius: 4)
                                    .fixedSize(horizontal: false,
                                               vertical: true)
                                    .frame(maxWidth: 560,
                                           alignment: .leading)
                                Button("Spieldaten auswählen") {
                                    isGameDataPanelVisible = true
                                }
                                .font(.headline)
                                .padding(.horizontal, 18)
                                .padding(.vertical, 10)
                                .background(Color.orange,
                                            in: Capsule())
                                .foregroundStyle(.black)
                            }
                            .padding(.top, 16)
                        }
                    }
                    .padding(.horizontal, margin)
                    .padding(.vertical, min(36, max(18,
                                                    height * 0.045)))
                    .frame(width: width, height: height)
                }
                .frame(width: width, height: height)
            }
        }
    }

    private var rescanPill: some View {
        VStack {
            HStack(spacing: 12) {
                ProgressView(value: gameDataImporter.scanProgress)
                    .frame(width: 160)
                Text("\(Int(gameDataImporter.scanProgress * 100)) % · \(loadingStageText)")
                    .font(.caption.bold())
                    .lineLimit(1)
                Button("Abbrechen") { gameDataImporter.cancelScan() }
                    .font(.caption.bold())
                    .padding(.horizontal, 10).padding(.vertical, 6)
                    .background(.red.opacity(0.8), in: Capsule())
            }
            .foregroundStyle(.white)
            .padding(.horizontal, 14).padding(.vertical, 10)
            .background(.black.opacity(0.65), in: Capsule())
            Spacer()
        }
        .padding(.top, 86)
    }

    // MARK: - Menu building blocks (MainMenu/PauseMenu CFX slots)

    /// Full-bleed artwork background that can never push the
    /// foreground off screen. LOADING_BACKGROUND_01 is 2048x1024
    /// (2:1); a bare scaledToFill in a ZStack sizes the whole
    /// stack to the filled image (1640 pt wide on an 1180 pt
    /// iPad) and centres the menu in that oversized stack, which
    /// cut the buttons on the left and the logo on the right in
    /// 2.4. The explicit frame + clipped pins the layout size to
    /// the screen; the gradient underneath means the screen is
    /// never plain black before UI.big is decoded.
    private func artworkBackground(blur: CGFloat,
                                   darken: Double) -> some View {
        GeometryReader { geo in
            ZStack {
                LinearGradient(
                    colors: [Color(red: 0.16, green: 0.02, blue: 0.03),
                             .black,
                             Color(red: 0.04, green: 0.03, blue: 0.10)],
                    startPoint: .topLeading, endPoint: .bottomTrailing)
                RadialGradient(
                    colors: [Color.orange.opacity(0.32), .clear],
                    center: UnitPoint(x: 0.80, y: 0.20),
                    startRadius: 20, endRadius: 540)
                if let background = uiImage("LOADING_BACKGROUND_01") {
                    background
                        .resizable()
                        .scaledToFill()
                        .frame(width: geo.size.width + blur * 4,
                               height: geo.size.height + blur * 4)
                        .blur(radius: blur)
                        .frame(width: geo.size.width,
                               height: geo.size.height)
                        .clipped()
                }
                Color.black.opacity(darken)
                LinearGradient(
                    colors: [.clear, .black.opacity(0.55)],
                    startPoint: .center, endPoint: .bottom)
            }
            .frame(width: geo.size.width, height: geo.size.height)
            .clipped()
        }
        .ignoresSafeArea()
    }

    /// SD_LOGO from the user's UI.big, or a typeset logo until
    /// the texture is decoded. Fixed frame: the logo is always
    /// fully visible and never changes the surrounding layout.
    private func logoView(width: CGFloat,
                          alignment: HorizontalAlignment) -> some View {
        Group {
            if let logo = uiImage("SD_LOGO") {
                logo.resizable().scaledToFit()
                    .frame(width: width, height: width * 0.72)
                    .shadow(color: .black.opacity(0.7), radius: 14)
            } else {
                VStack(alignment: alignment, spacing: 4) {
                    Text("SLEEPING DOGS")
                        .font(.system(size: width * 0.155,
                                      weight: .black))
                        .foregroundStyle(.white)
                        .shadow(color: .black, radius: 8)
                        .lineLimit(1)
                        .minimumScaleFactor(0.6)
                    Rectangle()
                        .fill(Color(red: 0.85, green: 0.10,
                                    blue: 0.12))
                        .frame(width: width * 0.92, height: 5)
                    Text("HONG KONG")
                        .font(.system(size: width * 0.075,
                                      weight: .bold))
                        .tracking(width * 0.03)
                        .foregroundStyle(Color.orange)
                        .shadow(color: .black, radius: 6)
                }
                .frame(width: width, height: width * 0.72,
                       alignment: alignment == .leading
                           ? .leading : .trailing)
            }
        }
    }

    /// Responsive menu metrics (iPad landscape first, smaller
    /// landscape heights still fit): every width derives from
    /// the GeometryReader size, so left column + right column +
    /// margins always add up to less than the screen width.
    private struct MenuMetrics {
        let width: CGFloat
        let height: CGFloat
        var margin: CGFloat { min(44, max(20, width * 0.04)) }
        var columnGap: CGFloat { 36 }
        var slotWidth: CGFloat {
            min(440, max(250, width * 0.40))
        }
        var slotHeight: CGFloat {
            min(54, max(36, height * 0.068))
        }
        var slotSpacing: CGFloat { height < 500 ? 8 : 12 }
        var logoWidth: CGFloat {
            min(300, max(150, min(width * 0.26, height * 0.38)))
        }
        var panelWidth: CGFloat {
            min(470, max(260, width - slotWidth - columnGap
                         - margin * 2))
        }
        var ccharHeight: CGFloat {
            height < 500 ? 36 : min(124, height * 0.16)
        }
        var titleSize: CGFloat { height < 500 ? 27 : 36 }
    }

    private func menuSlot(_ title: String, metrics: MenuMetrics,
                          highlighted: Bool = false,
                          action: @escaping () -> Void) -> some View {
        Button(action: {
            pressedSlot = title
            // Action first, cue deferred: audio must never block
            // or take down a menu tap (2.6 crash on every click).
            action()
            DispatchQueue.main.async { gameAudio.playUiAccept() }
        }) {
            ZStack(alignment: .leading) {
                if let slot = uiImage(highlighted
                    ? "BACKING_9SLICE_SLOTEXTRAWIDE"
                    : "BACKING_9SLICE_SLOTWIDE") {
                    slot.resizable()
                        .frame(width: metrics.slotWidth,
                               height: metrics.slotHeight)
                } else {
                    RoundedRectangle(cornerRadius: 10)
                        .fill(.black.opacity(0.55))
                        .overlay(RoundedRectangle(cornerRadius: 10)
                            .stroke(Color.orange.opacity(0.8),
                                    lineWidth: 1.5))
                        .frame(width: metrics.slotWidth,
                               height: metrics.slotHeight)
                }
                Text(title)
                    .font(.title3.bold())
                    .foregroundStyle(highlighted ||
                                     pressedSlot == title
                        ? Color(red: 1, green: 0.75, blue: 0.35)
                        : .white)
                    .lineLimit(1)
                    .minimumScaleFactor(0.7)
                    .padding(.leading, 30)
                    .padding(.trailing, 16)
                    .shadow(color: .black, radius: 3)
            }
            .frame(width: metrics.slotWidth,
                   height: metrics.slotHeight,
                   alignment: .leading)
            .contentShape(Rectangle())
        }
        .buttonStyle(.plain)
    }

    private var mainMenu: some View {
        GeometryReader { geo in
            let metrics = MenuMetrics(width: geo.size.width,
                                      height: geo.size.height)
            ZStack {
                artworkBackground(blur: 7, darken: 0.45)
                HStack(alignment: .top, spacing: metrics.columnGap) {
                    // Original layout: menu slots down the left,
                    // logo top-right over the Hong Kong artwork.
                    VStack(alignment: .leading,
                           spacing: metrics.slotSpacing) {
                        if let cchar = uiImage("CCHAR_MAINMENU") {
                            cchar.resizable().scaledToFit()
                                .frame(width: metrics.slotWidth * 0.66,
                                       height: metrics.ccharHeight,
                                       alignment: .leading)
                        }
                        Text(locDE(0xE3DD3AEA, "HAUPTMENÜ"))
                            .font(.system(size: metrics.titleSize,
                                          weight: .black))
                            .foregroundStyle(.white)
                            .shadow(color: .black, radius: 5)
                            .padding(.bottom, 4)
                        // WEITERSPIELEN only with a real save;
                        // Neues Spiel starts at M_STARTER (no
                        // more skipping to Vendor Extortion);
                        // SPIEL LADEN opens the save slot, not
                        // the game-data panel.
                        if hasSave {
                            menuSlot(locDE(0x4DC3D370,
                                           "WEITERSPIELEN"),
                                     metrics: metrics,
                                     highlighted: true) {
                                menuPanel = ""
                                enterGame()
                            }
                        }
                        menuSlot(locDE(0xD1D8801D, "Neues Spiel"),
                                 metrics: metrics,
                                 highlighted: !hasSave) {
                            menuPanel = ""
                            if hasSave {
                                confirmNewGame = true
                            } else {
                                startNewGame()
                            }
                        }
                        menuSlot(locDE(0x73C6A835, "SPIEL LADEN"),
                                 metrics: metrics) {
                            menuPanel = menuPanel == "saveload"
                                ? "" : "saveload"
                        }
                        menuSlot(locDE(0x57C6E5E0, "OPTIONEN"),
                                 metrics: metrics) {
                            menuPanel = menuPanel == "options"
                                ? "" : "options"
                        }
                        menuSlot(locDE(0x02C2D888, "STATISTIK"),
                                 metrics: metrics) {
                            menuPanel = menuPanel == "stats"
                                ? "" : "stats"
                        }
                        Spacer(minLength: 0)
                        if geo.size.height >= 500 {
                            Text("Version \(engineVersion) · Build \(buildNumber)")
                                .font(.caption)
                                .foregroundStyle(.white.opacity(0.65))
                                .onTapGesture {
                                    devTapCount += 1
                                    if devTapCount >= 5 {
                                        devTapCount = 0
                                        showDevMenu = true
                                    }
                                }
                        }
                    }
                    .frame(width: metrics.slotWidth,
                           alignment: .leading)
                    Spacer(minLength: 0)
                    VStack(alignment: .trailing, spacing: 18) {
                        logoView(width: metrics.logoWidth,
                                 alignment: .trailing)
                        if menuPanel == "options" {
                            optionsPanel(metrics: metrics)
                        } else if menuPanel == "stats" {
                            statsPanel(metrics: metrics)
                        } else if menuPanel == "saveload" {
                            saveLoadPanel(metrics: metrics)
                        }
                        Spacer(minLength: 0)
                    }
                    .frame(width: metrics.panelWidth,
                           alignment: .trailing)
                }
                .padding(.horizontal, metrics.margin)
                .padding(.vertical, min(36, max(16,
                                                geo.size.height * 0.045)))
                .frame(width: geo.size.width,
                       height: geo.size.height)
            }
            .frame(width: geo.size.width, height: geo.size.height)
        }
    }

    private func saveLoadPanel(metrics: MenuMetrics) -> some View {
        VStack(alignment: .leading, spacing: 10) {
            Text(locDE(0x73C6A835, "SPIEL LADEN"))
                .font(.headline).foregroundStyle(Color.orange)
            Text(locDE(0x7495F3B0, "AUTOMATISCHE SPEICHERUNG"))
                .font(.subheadline.bold())
                .foregroundStyle(.white.opacity(0.85))
            if hasSave {
                if !storyObjectiveText.isEmpty {
                    Text(storyObjectiveText)
                        .foregroundStyle(.white)
                        .fixedSize(horizontal: false, vertical: true)
                }
                if let saveDate {
                    Text(saveDate.formatted(date: .abbreviated,
                                            time: .shortened))
                        .font(.caption)
                        .foregroundStyle(.white.opacity(0.65))
                }
                smallMenuButton(locDE(0x73C6A835, "SPIEL LADEN"),
                                fill: true) {
                    menuPanel = ""
                    enterGame()
                }
            } else {
                Text(locDE(0xDFB1916A, "LEER"))
                    .font(.title3.bold())
                    .foregroundStyle(.white.opacity(0.85))
            }
        }
        .padding(18)
        .frame(width: metrics.panelWidth, alignment: .leading)
        .background(.black.opacity(0.6),
                    in: RoundedRectangle(cornerRadius: 16))
    }

    private func audioSlider(_ title: String,
                             value: Binding<Float>) -> some View {
        HStack(spacing: 10) {
            Text(title)
                .font(.caption.bold())
                .foregroundStyle(.white)
                .frame(width: 150, alignment: .leading)
                .lineLimit(2)
            Slider(value: value, in: 0...1)
                .tint(.orange)
            Text("\(Int(value.wrappedValue * 100))")
                .font(.caption.bold())
                .foregroundStyle(.white)
                .frame(width: 32, alignment: .trailing)
        }
    }

    private func optionsPanel(metrics: MenuMetrics) -> some View {
        // Original audio options (Options_Audio GFx): music /
        // dialogue / sfx / radio sliders with the original
        // German labels. Master is an engine addition. Demo
        // sound buttons and the day/night cheat moved to dev.
        VStack(alignment: .leading, spacing: 10) {
            Text(locDE(0xE818D71D, "AUDIO-OPTIONEN"))
                .font(.headline).foregroundStyle(Color.orange)
            audioSlider(locDE(0x49E1E12, "MUSIK-LAUTSTÄRKE"),
                        value: $gameAudio.musicVolume)
            audioSlider(locDE(0x4326C7AA, "DIALOG-LAUTSTÄRKE"),
                        value: $gameAudio.dialogueVolume)
            audioSlider(locDE(0xF9F0B88C,
                              "SPEZIALEFFEKT-LAUTSTÄRKE"),
                        value: $gameAudio.sfxVolume)
            audioSlider(locDE(0x22E09ED4, "RADIO-LAUTSTÄRKE"),
                        value: $gameAudio.radioVolume)
            audioSlider("MASTER (Engine)",
                        value: $gameAudio.masterVolume)
            Toggle(locDE(0xB976A6AB, "UNTERTITEL"),
                   isOn: $subtitlesEnabled)
                .foregroundStyle(.white)
                .onChange(of: subtitlesEnabled) { _, value in
                    UserDefaults.standard.set(
                        value, forKey: "sd.ui.subtitles")
                }
        }
        .padding(18)
        .frame(width: metrics.panelWidth, alignment: .leading)
        .background(.black.opacity(0.6),
                    in: RoundedRectangle(cornerRadius: 16))
    }

    private func statsPanel(metrics: MenuMetrics) -> some View {
        // Real save values only; no invented face percentage.
        VStack(alignment: .leading, spacing: 8) {
            Text(locDE(0x02C2D888, "STATISTIK"))
                .font(.headline).foregroundStyle(Color.orange)
            if hasSave {
                // No cash/XP rows: rewards/progression are not
                // decoded yet (always zero), so HK$ 0 / EP 0
                // would fake a working economy.
                statsRow(locDE(0x52370A41, "MISSIONEN"),
                         "\(saveField(0).nonzeroBitCount) / 12")
                if !storyObjectiveText.isEmpty {
                    statsRow("Ziel", storyObjectiveText)
                }
            } else {
                Text(locDE(0xDFB1916A, "LEER"))
                    .foregroundStyle(.white.opacity(0.85))
            }
            statsRow("Stadtteil", input.districtName)
        }
        .font(.callout)
        .foregroundStyle(.white)
        .padding(18)
        .frame(width: metrics.panelWidth, alignment: .leading)
        .background(.black.opacity(0.6),
                    in: RoundedRectangle(cornerRadius: 16))
    }

    private func statsRow(_ label: String,
                          _ value: String) -> some View {
        HStack(alignment: .firstTextBaseline, spacing: 12) {
            Text(label)
                .foregroundStyle(.white.opacity(0.75))
            Spacer(minLength: 8)
            Text(value)
                .bold()
                .multilineTextAlignment(.trailing)
                .fixedSize(horizontal: false, vertical: true)
        }
    }

    private func smallMenuButton(_ title: String,
                                 sound: GameAudioCue = .uiClick,
                                 fill: Bool = false,
                                 action: @escaping () -> Void) -> some View {
        Button(action: {
            action()
            DispatchQueue.main.async { gameAudio.playCue(sound) }
        }) {
            Text(title)
                .font(.callout.bold())
                .foregroundStyle(.white)
                .lineLimit(1)
                .minimumScaleFactor(0.75)
                .frame(maxWidth: fill ? CGFloat.infinity : nil)
                .padding(.horizontal, 14).padding(.vertical, 9)
                .background(.black.opacity(0.55), in: Capsule())
                .overlay(Capsule().stroke(Color.orange.opacity(0.7),
                                           lineWidth: 1))
        }
        .buttonStyle(.plain)
    }

    private var pauseMenu: some View {
        GeometryReader { geo in
            let metrics = MenuMetrics(width: geo.size.width,
                                      height: geo.size.height)
            ZStack {
                Color.black.opacity(0.55).ignoresSafeArea()
                HStack(alignment: .top, spacing: metrics.columnGap) {
                    VStack(alignment: .leading,
                           spacing: metrics.slotSpacing) {
                        if geo.size.height >= 500,
                           let cchar = uiImage("CCHAR_PAUSED") {
                            cchar.resizable().scaledToFit()
                                .frame(width: metrics.slotWidth * 0.66,
                                       height: metrics.ccharHeight,
                                       alignment: .leading)
                        }
                        Text(locDE(0x7BF0A7FA, "PAUSE"))
                            .font(.system(size: metrics.titleSize,
                                          weight: .black))
                            .foregroundStyle(.white)
                            .shadow(color: .black, radius: 5)
                        // No mc_money/mc_face/mc_police row:
                        // cash/XP progression is not decoded
                        // (inert zeros), displaying it faked a
                        // working economy (fake-UI pass).
                        menuSlot(locDE(0x4DC3D370, "WEITERSPIELEN"),
                                 metrics: metrics,
                                 highlighted: true) {
                            input.isPaused = false
                            menuPanel = ""
                        }
                        menuSlot(locDE(0x14BC6459, "KARTE"),
                                 metrics: metrics) {
                            showMap = true
                        }
                        menuSlot(locDE(0x52370A41, "MISSIONEN"),
                                 metrics: metrics) {
                            menuPanel = menuPanel == "missions"
                                ? "" : "missions"
                        }
                        menuSlot(locDE(0x596BEACE, "UPGRADES"),
                                 metrics: metrics) {
                            menuPanel = menuPanel == "upgrades"
                                ? "" : "upgrades"
                        }
                        menuSlot(locDE(0x57C6E5E0, "OPTIONEN"),
                                 metrics: metrics) {
                            menuPanel = menuPanel == "options"
                                ? "" : "options"
                        }
                        menuSlot("STEUERUNG",
                                 metrics: metrics) {
                            input.isPaused = false
                            menuPanel = ""
                            showHUDEditor = true
                        }
                        menuSlot(locDE(0xE3DD3AEA, "HAUPTMENÜ"),
                                 metrics: metrics) {
                            input.isPaused = false
                            showMainMenu = true
                            menuPanel = ""
                        }
                        Spacer(minLength: 0)
                    }
                    .frame(width: metrics.slotWidth,
                           alignment: .leading)
                    Spacer(minLength: 0)
                    VStack(alignment: .trailing, spacing: 18) {
                        if let crest = uiImage("PAUSE_LOGO_POLICE_BLUR") {
                            crest.resizable().scaledToFit()
                                .frame(width: metrics.logoWidth,
                                       height: metrics.logoWidth * 0.72)
                                .opacity(0.85)
                        }
                        if menuPanel == "options" {
                            optionsPanel(metrics: metrics)
                        } else if menuPanel == "missions" {
                            missionsPanel(metrics: metrics)
                        } else if menuPanel == "upgrades" {
                            VStack(alignment: .leading, spacing: 8) {
                                Text(locDE(0x596BEACE, "UPGRADES"))
                                    .font(.headline)
                                    .foregroundStyle(Color.orange)
                                Text(locDE(0xF46A5CA2, "Triaden-Upgrades erhalten Sie durch die Erhöhung Ihrer Triadenstufe. Upgrades enthalten neue Angriffe und Boni."))
                                    .foregroundStyle(.white)
                                    .fixedSize(horizontal: false,
                                               vertical: true)
                            }
                            .padding(18)
                            .frame(width: metrics.panelWidth,
                                   alignment: .leading)
                            .background(
                                .black.opacity(0.6),
                                in: RoundedRectangle(
                                    cornerRadius: 16))
                        }
                        Spacer(minLength: 0)
                    }
                    .frame(width: metrics.panelWidth,
                           alignment: .trailing)
                }
                .padding(.horizontal, metrics.margin)
                .padding(.vertical, min(36, max(16,
                                                geo.size.height * 0.045)))
                .frame(width: geo.size.width,
                       height: geo.size.height)
            }
            .frame(width: geo.size.width, height: geo.size.height)
        }
    }

    /// Mission list in real chain order with save state
    /// (locked / available / active / completed from core).
    private func missionsPanel(metrics: MenuMetrics) -> some View {
        let count = Int(sdieStoryMissionCount())
        let order = (0..<count).sorted {
            sdieStoryChainRank(Int32($0)) <
                sdieStoryChainRank(Int32($1))
        }
        return ScrollView {
            VStack(alignment: .leading, spacing: 7) {
                Text(locDE(0x52370A41, "MISSIONEN"))
                    .font(.headline)
                    .foregroundStyle(Color.orange)
                if !storyObjectiveText.isEmpty {
                    Text(storyObjectiveText)
                        .font(.callout.bold())
                        .foregroundStyle(.white)
                }
                ForEach(order, id: \.self) { index in
                    HStack(spacing: 8) {
                        Text(missionStateSymbol(index))
                            .foregroundStyle(.white.opacity(0.8))
                        Text(missionTitle(index))
                            .foregroundStyle(
                                missionStateSymbol(index) == "🔒"
                                    ? .white.opacity(0.45) : .white)
                            .lineLimit(1)
                        Spacer(minLength: 0)
                        if let slice = sdieStoryGamesliceId(
                            Int32(index)) {
                            Text(String(cString: slice))
                                .font(.caption2)
                                .foregroundStyle(
                                    .white.opacity(0.5))
                        }
                    }
                    .font(.callout)
                }
            }
            .padding(18)
            .frame(width: metrics.panelWidth, alignment: .leading)
        }
        .frame(height: 380)
        .background(.black.opacity(0.6),
                    in: RoundedRectangle(cornerRadius: 16))
    }

    private func missionStateSymbol(_ index: Int) -> String {
        if saveField(0) & (1 << index) != 0 { return "✓" }
        if saveField(1) == index { return "▶" }
        let available = sdieStoryIsAvailable(
            UInt32(saveField(0)), UInt32(saveField(8)),
            Int32(index)) == 1
        return available ? "●" : "🔒"
    }

    // MARK: - In-game HUD (Hud CFX layout)

    private var regionTextureName: String {
        let name = input.districtName.lowercased()
        if name.contains("central") || name.contains("soho") {
            return "HUD_REGION_CT"
        }
        if name.contains("kennedy") { return "HUD_REGION_KT" }
        if name.contains("aberdeen") { return "HUD_REGION_AB" }
        return "HUD_REGION_NP"
    }

    /// Subtitle with speaker from the real NIS cue label when
    /// dialogue audio is playing (cue label carries the
    /// speaker, e.g. NIS_VENDOR_EXTORTION_INTRO_WINSTON_1).
    private var subtitleDisplayText: String {
        let label = gameAudio.dialogueCueLabel
        guard !label.isEmpty else { return input.subtitleText }
        let parts = label.split(separator: "_")
        guard parts.count >= 2 else { return input.subtitleText }
        let speaker = parts[parts.count - 2].capitalized
        return "\(speaker): \(input.subtitleText)"
    }

    private var gameHUD: some View {
        // Fake-UI pass: no objective title/distance, no HK$
        // counter, no info toast. Objective/marker positions
        // and cash/XP progression are not runtime-capable yet
        // (placeholder script markers, inert rewards), and the
        // toast texts were invented shouts. What remains is
        // original-asset UI: region plate flash, minimap from
        // real tiles, NIS subtitles, plus the pause touch
        // target (real action, no generic circle chrome).
        VStack(spacing: 0) {
            HStack(alignment: .top, spacing: 14) {
                if input.counterPrompt {
                    // Original tutorial string, not an
                    // invented shout.
                    Text(locDE(0x8561ACEF, "Kontern Sie, wenn über einem Gegner das Alarmsymbol erscheint."))
                        .font(.caption.bold())
                        .foregroundStyle(.red)
                        .shadow(color: .black, radius: 4)
                        .frame(maxWidth: 300,
                               alignment: .leading)
                }
                Spacer()
                // Region plate flash on district change
                if Date() < regionFlashUntil,
                   let region = uiImage(regionTextureName) {
                    region.resizable().scaledToFit()
                        .frame(width: 280, height: 140)
                        .shadow(color: .black.opacity(0.6), radius: 10)
                }
                Spacer()
                Button {
                    input.isPaused = true
                } label: {
                    Image(systemName: "pause.fill")
                        .font(.title3.bold())
                        .foregroundStyle(.white)
                        .shadow(color: .black, radius: 4)
                        .frame(width: 48, height: 48)
                        .contentShape(Rectangle())
                }
            }
            .padding(.horizontal, 20)
            .padding(.top, 14)

            Spacer()

            HStack(alignment: .bottom, spacing: 16) {
                minimap
                    .padding(.bottom, 150)
                Spacer()
                VStack(alignment: .trailing, spacing: 10) {
                    if subtitlesEnabled &&
                        !input.subtitleText.isEmpty {
                        Text(subtitleDisplayText)
                            .font(.headline)
                            .multilineTextAlignment(.center)
                            .padding(10)
                            .background(.black.opacity(0.7),
                                        in: RoundedRectangle(cornerRadius: 12))
                            .foregroundStyle(.white)
                    }
                }
                .padding(.bottom, 190)
            }
            .padding(20)
        }
    }

    // MARK: - Minimap (bottom-left, circular, health arc)

    /// MMAP_CHIP world-map transform, fitted offline by template
    /// matching the per-cell MINIMAP_CELL textures (whose
    /// UIMinimapTile chunks carry exact world points) into the
    /// stitched 3328x2560 chip canvas: 8 cells, residual < 0.01 px.
    /// px = 0.66252*x + 1536.11, py = 1503.41 - 0.66267*y
    /// (1 map px = 1.509 m; a 256 px chip covers 386 m). The old
    /// 1 px = 1 m formula put Night Market in the harbour and the
    /// Ferry Terminal off-canvas (2.2 "empty minimap").
    private var playerMapPixel: (x: Float, y: Float) {
        // Transform lives in core (host-tested) now.
        var out = [Float](repeating: 0, count: 2)
        sdieMinimapPixel(input.playerGamePosition.x,
                         input.playerGamePosition.y, &out)
        return (out[0], out[1])
    }

    private func mapPixel(gameX: Float,
                          gameY: Float) -> (x: Float, y: Float) {
        var out = [Float](repeating: 0, count: 2)
        sdieMinimapPixel(gameX, gameY, &out)
        return (out[0], out[1])
    }

    private func chipName(_ chipX: Int, _ chipY: Int) -> String {
        "MMAP_CHIP_\(chipX)_\(chipY)_WORLDMAP"
    }

    private var centerChip: (x: Int, y: Int) {
        let pixel = playerMapPixel
        return (Int(max(0, min(3072, (pixel.x / 256).rounded(.down) * 256))),
                Int(max(0, min(2304, (pixel.y / 256).rounded(.down) * 256))))
    }

    private func loadMinimapTiles() {
        let center = centerChip
        var names: [String] = []
        for dx in [-256, 0, 256] {
            for dy in [-256, 0, 256] {
                let cx = center.x + dx
                let cy = center.y + dy
                if cx >= 0 && cx <= 3072 && cy >= 0 && cy <= 2304 {
                    names.append(chipName(cx, cy))
                }
            }
        }
        loadUITextures(names)
    }

    /// 386 m window (256 map px) centred on Wei, stitched from the 3x3 real
    /// tiles around him, brightened (raw tiles are near-black),
    /// clipped to the original circular ring, health arc on
    /// the left (red) from the original meter textures.
    private var minimap: some View {
        // Mask diameter + ring diameter from the original Hud
        // movie anchors (circle_mask 139 pt, mcOuterRing
        // 256 pt on the 720 pt stage); the ring is drawn at
        // its original proportion around the mask instead of
        // squeezed to the mask size.
        let size: CGFloat = minimapMaskDiameter
        let ringSize: CGFloat = minimapRingDiameter
        let scale = size / 256
        let pixel = playerMapPixel
        let center = centerChip
        // Only a player-set waypoint blips; script-step story
        // markers are placeholders and must not pose as real
        // objective positions (fake-UI pass).
        let waypointBlip = blipOffset(for: waypointGamePosition,
                                      scale: scale)
        // No real tile decoded -> no minimap at all instead of
        // an empty generic circle.
        let hasTile = [-256, 0, 256].contains { dx in
            [-256, 0, 256].contains { dy in
                uiImages[chipName(center.x + dx,
                                  center.y + dy)] != nil
            }
        }
        return ZStack {
          if hasTile {
            ZStack {
                ForEach([-256, 0, 256], id: \.self) { dx in
                    ForEach([-256, 0, 256], id: \.self) { dy in
                        if let tile = uiImage(chipName(center.x + dx,
                                                       center.y + dy)) {
                            tile.resizable()
                                .interpolation(.medium)
                                .brightness(0.28)
                                .contrast(1.15)
                                .frame(width: size, height: size)
                                // ZStack centres the tile, so the
                                // offset is tile centre minus Wei's
                                // pixel. The old "- size / 2" shifted
                                // every tile half a window up-left:
                                // the ring showed background and the
                                // centre arrow was not on Wei (2.4).
                                .offset(
                                    x: (CGFloat(center.x + dx) + 128 -
                                        CGFloat(pixel.x)) * scale,
                                    y: (CGFloat(center.y + dy) + 128 -
                                        CGFloat(pixel.y)) * scale)
                        }
                    }
                }
            }
            .frame(width: size, height: size)
            .clipShape(Circle())
            if let ring = uiImage("HUD_MINIMAP_OUTER_RING") {
                ring.resizable()
                    .frame(width: ringSize, height: ringSize)
            }
            if let north = uiImage("ICON_NORTH") {
                north.resizable().frame(width: 20, height: 20)
                    .offset(y: -size / 2 - 2)
            }
            if let waypointBlip,
               let marker = uiImage(
                   "ICON_GLOBAL_MINIMAP_SECONDARYMARKER") {
                marker.resizable().scaledToFit()
                    .frame(width: 26, height: 26)
                    .offset(x: waypointBlip.x, y: waypointBlip.y)
            }
            // Wei, centre arrow rotated with the camera.
            // Original MG_PLAYER_ARROW texture when decoded,
            // SF Symbol only as fallback.
            if let arrow = uiImage("MG_PLAYER_ARROW") {
                arrow.resizable().scaledToFit()
                    .frame(width: 30, height: 30)
                    .shadow(color: .black, radius: 3)
                    .rotationEffect(
                        .radians(Double(-input.cameraYaw)))
            }
            // Health only (real combat state, original meter
            // textures). The face arc read faceProgress, which
            // nothing ever updates -- a permanently empty fake
            // meter, removed.
            meterArc(fraction: CGFloat(min(1, max(0, input.playerHealth / 100))),
                     mirrored: true, tint: Color(red: 1, green: 0.25, blue: 0.2))
                .offset(x: -size / 2 - 8)
          }
        }
        .frame(width: max(size, ringSize) + 56,
               height: max(size, ringSize) + 16)
        .onChange(of: center.x) { _, _ in loadMinimapTiles() }
        .onChange(of: center.y) { _, _ in loadMinimapTiles() }
        .onTapGesture { showMap = true }
    }

    private func blipOffset(
        for target: SIMD2<Float>?,
        scale: CGFloat) -> (x: CGFloat, y: CGFloat)? {
        guard let target else { return nil }
        let player = playerMapPixel
        let targetPixel = mapPixel(gameX: target.x, gameY: target.y)
        var dx = CGFloat(targetPixel.x - player.x) * scale
        var dy = CGFloat(targetPixel.y - player.y) * scale
        let length = sqrt(dx * dx + dy * dy)
        if length > 78 {
            dx *= 78 / length
            dy *= 78 / length
        }
        return (dx, dy)
    }

    private func meterArc(fraction: CGFloat, mirrored: Bool,
                          tint: Color?) -> some View {
        ZStack {
            if let tattoo = uiImage("HUD_METERTATTOO") {
                tattoo.resizable().scaledToFit()
                    .frame(width: 52, height: 168)
                    .scaleEffect(x: mirrored ? -1 : 1, y: 1)
                    .opacity(0.9)
            }
            if let stroke = uiImage("HUD_METERSTROKE") {
                stroke.resizable().scaledToFit()
                    .frame(width: 52, height: 168)
                    .scaleEffect(x: mirrored ? -1 : 1, y: 1)
            }
            if let fill = uiImage("HUD_METERFILL") {
                fill.resizable().scaledToFit()
                    .frame(width: 34, height: 168)
                    .scaleEffect(x: mirrored ? -1 : 1, y: 1)
                    .colorMultiply(tint ?? .white)
                    .mask(alignment: .bottom) {
                        Rectangle()
                            .frame(height: 168 * max(0.04, fraction))
                    }
            }
        }
        .frame(width: 52, height: 168)
    }

    /// KARTE: large stitched map (same real tiles, 768 map px = 1.16 km window).
    private var bigMap: some View {
        let size: CGFloat = 560
        let scale = size / 768
        let pixel = playerMapPixel
        let center = centerChip
        return ZStack {
            Color.black.opacity(0.82).ignoresSafeArea()
            VStack(spacing: 14) {
                HStack {
                    if let region = uiImage(regionTextureName) {
                        region.resizable().scaledToFit()
                            .frame(width: 220, height: 110)
                    }
                    Text(locDE(0x14BC6459, "KARTE"))
                        .font(.system(size: 32, weight: .black))
                        .foregroundStyle(.white)
                    Spacer()
                    smallMenuButton(locDE(0x75D554FE, "ZURÜCK"),
                                    sound: .uiBack) {
                        showMap = false
                    }
                }
                .frame(width: size)
                ZStack {
                    RoundedRectangle(cornerRadius: 18)
                        .fill(Color(red: 0.04, green: 0.09,
                                    blue: 0.16).opacity(0.9))
                    ForEach([-256, 0, 256], id: \.self) { dx in
                        ForEach([-256, 0, 256], id: \.self) { dy in
                            if let tile = uiImage(chipName(center.x + dx,
                                                           center.y + dy)) {
                                tile.resizable()
                                    .brightness(0.28)
                                    .contrast(1.15)
                                    .frame(width: 256 * scale,
                                           height: 256 * scale)
                                    // Same centre-relative offset
                                    // as the minimap (tile centre
                                    // minus Wei's pixel).
                                    .offset(
                                        x: (CGFloat(center.x + dx) + 128 -
                                            CGFloat(pixel.x)) * scale,
                                        y: (CGFloat(center.y + dy) + 128 -
                                            CGFloat(pixel.y)) * scale)
                            }
                        }
                    }
                    if let waypoint = waypointGamePosition,
                       let icon = uiImage(
                           "ICON_GLOBAL_MINIMAP_SECONDARYMARKER") {
                        let wp = mapPixel(gameX: waypoint.x,
                                          gameY: waypoint.y)
                        icon.resizable().scaledToFit()
                            .frame(width: 32, height: 32)
                            .offset(
                                x: (CGFloat(wp.x) -
                                    CGFloat(pixel.x)) * scale,
                                y: (CGFloat(wp.y) -
                                    CGFloat(pixel.y)) * scale)
                    }
                    if let arrow = uiImage("MG_PLAYER_ARROW") {
                        arrow.resizable().scaledToFit()
                            .frame(width: 34, height: 34)
                            .shadow(color: .black, radius: 3)
                            .rotationEffect(.radians(
                                Double(-input.cameraYaw)))
                    }
                    if let north = uiImage("ICON_NORTH") {
                        north.resizable().frame(width: 24, height: 24)
                            .offset(y: -size / 2 + 20)
                    }
                }
                .frame(width: size, height: size)
                .contentShape(Rectangle())
                .onTapGesture { location in
                    // Tap sets the waypoint (WorldMap
                    // "Waypoint" export). Inverse of the core
                    // minimap transform; no GPS route is
                    // claimed until a road graph exists.
                    let mapPx = Float(pixel.x) +
                        Float(location.x - size / 2) / Float(scale)
                    let mapPy = Float(pixel.y) +
                        Float(location.y - size / 2) / Float(scale)
                    waypointGamePosition = SIMD2(
                        (mapPx - 1536.11) / 0.66252,
                        (1503.41 - mapPy) / 0.66267)
                    gameAudio.playCue(.uiClick)
                }
                .clipShape(RoundedRectangle(cornerRadius: 18))
                .overlay(RoundedRectangle(cornerRadius: 18)
                    .stroke(Color.orange.opacity(0.8), lineWidth: 2))
                Text(input.districtName)
                    .font(.headline)
                    .foregroundStyle(.white)
                HStack(spacing: 18) {
                    // Legend only for markers the map really
                    // draws (player waypoint); mission/case/
                    // safehouse/race/favor markers do not exist
                    // yet and must not be advertised.
                    mapLegend("ICON_GLOBAL_MINIMAP_SECONDARYMARKER",
                              "Wegpunkt")
                }
            }
            .padding(28)
        }
        .onAppear { loadMinimapTiles() }
    }

    private func mapLegend(_ icon: String,
                           _ title: String) -> some View {
        HStack(spacing: 5) {
            if let image = uiImage(icon) {
                image.resizable().scaledToFit()
                    .frame(width: 22, height: 22)
            }
            Text(title)
                .font(.caption.bold())
                .foregroundStyle(.white.opacity(0.9))
        }
    }

    // MARK: - Dev menu (only place for debug/diagnostics)

    private var devMenu: some View {
        ZStack {
            Color.black.opacity(0.72).ignoresSafeArea()
            VStack(alignment: .leading, spacing: 14) {
                HStack {
                    Text("DEV-MENÜ")
                        .font(.headline)
                        .foregroundStyle(Color.orange)
                    Spacer()
                    smallMenuButton("Schließen") {
                        showDevMenu = false
                    }
                }
                debugHUD
            }
            .padding(20)
            .frame(maxWidth: 640, alignment: .leading)
        }
    }

    // MARK: - Debug HUD (dev menu only)

    // Debug HUD is split into small sub-expressions with
    // explicitly typed String helpers: the single VStack with
    // long interpolations made the Swift type checker time out
    // ("unable to type-check this expression in reasonable
    // time", ContentView:1855).
    private var debugCityTitle: String {
        if gameDataImporter.extractionStats.cityCatalog.isComplete {
            return "Sleeping Dogs — Hong Kong (ganze Stadt)"
        }
        if gameDataImporter.extractionStats.scenes.isEmpty {
            return "Sleeping Dogs — Hong Kong Night Street"
        }
        return "Sleeping Dogs — North Point Night Market"
    }

    private var debugIntroLine: String {
        let missions: Int32 = sdieIntroMissionCount()
        let nis: Int32 = sdieIntroNisCount()
        let valid: String = sdieIntroValidate() == 1 ? "ja" : "nein"
        return "Intro-Katalog: \(missions) Missionen, "
            + "\(nis) NIS, valide: \(valid) (noch nicht spielbar)"
    }

    private var debugFpsLine: String {
        let format: String = "FPS %.0f · %.1f ms avg · %.1f ms worst"
            + " · 1%% low %.0f · Scale %.0f%%"
        return String(
            format: format,
            input.framesPerSecond,
            input.frameTimeMilliseconds,
            input.worstFrameTimeMilliseconds,
            input.onePercentLowFramesPerSecond,
            input.renderScale * 100)
    }

    private var debugTexturesLine: String {
        let total: Int = gameDataImporter.realTextures.count
        let validated: Int = gameDataImporter.realTextures
            .filter { $0.isValidated }.count
        let meshes: Int =
            gameDataImporter.extractionStats.realMeshes.count
        let diffuse: Int =
            gameDataImporter.extractionStats.diffuseMapped
        return "Real textures: \(total) (validated \(validated)) · "
            + "Real meshes: \(meshes) · "
            + "Diffuse mapped: \(diffuse)"
    }

    private var debugQcmpLine: String {
        let ok: Int = gameDataImporter.extractionStats.qcmpSuccesses
        let verts: Int = gameDataImporter.extractionStats.realVertices
        return "QCMP OK: \(ok) · \(verts) verts"
    }

    private var debugGfxLine: String {
        let chunks = gameDataImporter.extractionStats.gfxChunks
        let names: String = chunks.keys.sorted()
            .joined(separator: ", ")
        let mask: Int = Int(minimapMaskDiameter)
        let ring: Int = Int(minimapRingDiameter)
        let origin: String = gfxAnchors["Hud/circle_mask"] != nil
            ? "(Original Hud)" : "(Fallback, Hud-Chunk fehlt)"
        return "GFx-Movies: \(chunks.count) (\(names)) · "
            + "Anker: \(gfxAnchors.count) · Minimap-Maske "
            + "\(mask)pt/Ring \(ring)pt \(origin)"
    }

    private var debugStoryLine: String {
        let mask: Int = saveField(8)
        return "Story: Slice \(introSlice), "
            + "Intro-Maske \(mask), Ziel: \(storyObjectiveText)"
    }

    private var debugIntroRuntimeLine: String {
        let reach: Int32 = sdieCampaignReachIndicatorCount()
        let anchors: Int32 = sdieCampaignAnchorCount()
        let nis: Int32 = sdieCampaignNisCameraCount()
        return "Intro-Runtime: \(reach)/65 Objectives mit echtem "
            + "XML-Indikator, \(anchors) identifizierte Anker, "
            + "\(nis) NIS-Szenen mit Kamera-Clip (Playback offen)"
    }

    @ViewBuilder
    private var debugHeader: some View {
        Text(debugCityTitle)
            .font(.headline)
        Text(milestoneName)
            .font(.caption)
        Text(debugIntroLine)
            .font(.caption)
        Text("Version \(engineVersion) · Build \(buildNumber)")
        Text(debugFpsLine)
        Text(String(format: "Position %.1f, %.1f",
                    input.playerPosition.x, input.playerPosition.z))
        Text(debugTexturesLine)
        Text(debugQcmpLine)
        Text(debugGfxLine)
        Text(characterLine)
        if !input.sceneMeshNames.isEmpty {
            Text(input.sceneMeshNames).lineLimit(2)
        }
        if !input.nearbyText.isEmpty {
            Text(input.nearbyText).lineLimit(1)
        }
    }

    @ViewBuilder
    private var debugButtons: some View {
        HStack(spacing: 10) {
            smallMenuButton("Texturen") { isTextureGalleryVisible = true }
            smallMenuButton("Game Data") { isGameDataPanelVisible = true }
            smallMenuButton("Menümusik") {
                gameAudio.attach(folderURL: gameDataImporter.resolveGameFolderURL())
                gameAudio.startMenuMusic()
            }
            smallMenuButton("Ambient") {
                gameAudio.startCityAmbient()
            }
            smallMenuButton("Score") {
                gameAudio.playLongForm(.scoreA)
            }
            smallMenuButton("Radio (offen)") { gameAudio.startRadio() }
            smallMenuButton("Audio stoppen") { gameAudio.stopAll() }
        }
        HStack(spacing: 10) {
            smallMenuButton("Dialog VE-Intro") {
                gameAudio.attach(folderURL: gameDataImporter.resolveGameFolderURL())
                gameAudio.playDialogueStream(streamId: 440435669)
            }
            smallMenuButton(input.isNight ? "Tag" : "Nacht") {
                input.isNight.toggle()
            }
            smallMenuButton("Intro-Slice weiter") {
                devAdvanceIntroSlice()
            }
            smallMenuButton("Spielstand löschen") {
                saveData = nil
                introSlice = 0
                persistStorySave()
            }
        }
    }

    @ViewBuilder
    private var debugFooter: some View {
        Text("Audio: \(gameAudio.status)")
        if !gameAudio.dialogueCueLabel.isEmpty {
            Text("Dialog-Cue: \(gameAudio.dialogueCueLabel)")
        }
        Text(debugStoryLine)
        Text(debugIntroRuntimeLine)
        Text("Komponenten (FOUND/EXTRACTED/CONVERTED/INTEGRATED/FUNCTIONAL/HOST-TESTED/VERIFIED):")
            .font(.caption.bold())
        ForEach(0..<Int(sdieIntroStatusCount()), id: \.self) {
            index in
            VStack(alignment: .leading, spacing: 1) {
                Text(statusLine(index))
                if let gap = sdieIntroStatusGap(Int32(index)) {
                    Text(String(cString: gap))
                        .foregroundStyle(.white.opacity(0.6))
                }
            }
        }
    }

    private var debugHUD: some View {
        VStack(alignment: .leading, spacing: 4) {
            debugHeader
            debugButtons
            debugFooter
        }
        .font(.system(.caption, design: .monospaced))
        .foregroundStyle(.white)
        .padding(12)
        .background(.black.opacity(0.65), in: RoundedRectangle(cornerRadius: 14))
        .frame(maxWidth: 560, alignment: .leading)
    }

    private func statusLine(_ index: Int) -> String {
        let name = sdieIntroStatusName(Int32(index))
            .map { String(cString: $0) } ?? "?"
        let flags = sdieIntroStatusFlags(Int32(index))
        let labels: [(UInt32, String)] = [
            (1, "FOUND"), (2, "EXTRACTED"), (4, "CONVERTED"),
            (8, "INTEGRATED"), (16, "FUNCTIONAL"),
            (256, "HOST-TESTED"), (32, "VERIFIED"),
        ]
        let parts = labels.filter { flags & $0.0 != 0 }
            .map { $0.1 }
        return "\(name): \(parts.joined(separator: " · "))"
    }

    private var characterLine: String {
        let meshes = gameDataImporter.extractionStats.realMeshes
        let character = meshes.first {
            let name = $0.name.uppercased()
            return name.contains("WEI") || name.contains("SHEN") ||
                name.contains("PLAYER") || name.contains("HERO")
        } ?? meshes.first {
            $0.name.uppercased().contains("ULTRALOWPED")
        } ?? meshes.first {
            $0.archivePath.lowercased().contains("characters") &&
            $0.name.uppercased().contains("SKIN")
        }
        if let character {
            let name = character.name.uppercased()
            if name.contains("WEI") || name.contains("SHEN") {
                return "Charakter: Wei Shen (\(character.name), echtes Mesh)"
            }
            return "Charakter: \(character.name) (echtes Mesh)"
        }
        return gameDataImporter.isScanning
            ? "Charakter: wird aus Characters.big geladen…"
            : "Charakter: Wei-Shen-Figur (Mesh folgt nach Scan)"
    }

    private func simdLength(_ a: SIMD3<Float>, _ b: SIMD3<Float>) -> Float {
        let dx = a.x - b.x
        let dz = a.z - b.z
        return sqrt(dx * dx + dz * dz)
    }

    // MARK: - Touch controls

    private var cameraDragGesture: some Gesture {
        // Free look (2.2.0): full 360-degree orbit, pitch from
        // looking up at the towers to down at Wei's feet.
        DragGesture(minimumDistance: 4)
            .onChanged { value in
                input.cameraLookActive = true
                if let last = lastCameraDrag {
                    var yaw = input.cameraLookYaw -
                        Float(value.translation.width - last.width) * 0.009
                    while yaw > Float.pi { yaw -= 2 * Float.pi }
                    while yaw < -Float.pi { yaw += 2 * Float.pi }
                    input.cameraLookYaw = yaw
                    input.cameraLookPitch = min(0.85, max(-0.55,
                        input.cameraLookPitch +
                        Float(value.translation.height - last.height) * 0.007))
                }
                lastCameraDrag = value.translation
            }
            .onEnded { _ in
                lastCameraDrag = nil
                input.cameraLookActive = false
            }
    }

    // MARK: - Texture gallery (diagnostic)

    private var textureGallery: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Text("Real textures from perm/temp pairs (score >= 90 = exact decode)")
                    .font(.headline)
                Spacer()
                Button("Close") { isTextureGalleryVisible = false }
            }
            ScrollView {
                LazyVGrid(columns: [GridItem(.adaptive(minimum: 170))], spacing: 12) {
                    ForEach(Array(gameDataImporter.realTextures.enumerated()),
                            id: \.offset) { _, texture in
                        VStack(spacing: 4) {
                            Text(texture.name.isEmpty ? texture.format : texture.name)
                                .font(.caption.bold()).lineLimit(2)
                            ForEach(Array(texture.variants.prefix(1).enumerated()),
                                    id: \.offset) { _, variant in
                                VStack(spacing: 2) {
                                    if let image = galleryImage(
                                        rgba: variant.rgbaData,
                                        width: variant.width,
                                        height: variant.height) {
                                        Image(uiImage: image)
                                            .resizable()
                                            .interpolation(.none)
                                            .aspectRatio(contentMode: .fit)
                                            .frame(height: 84)
                                            .border(variant.score >= 90
                                                ? Color.green : Color.red,
                                                width: 3)
                                    }
                                    Text("\(variant.width)x\(variant.height) score \(variant.score) \(variant.interpretation)")
                                        .font(.caption2)
                                        .foregroundStyle(.secondary)
                                        .lineLimit(2)
                                }
                            }
                            if texture.variants.isEmpty {
                                Text("\(texture.width)x\(texture.height) score \(texture.validationScore) \(texture.interpretation)")
                                    .font(.caption2).foregroundStyle(.secondary)
                            }
                        }
                    }
                }
            }
        }
        .padding(16)
        .background(.regularMaterial, in: RoundedRectangle(cornerRadius: 18))
        .padding(16)
    }

    private func galleryImage(rgba: Data?, width: Int, height: Int) -> UIImage? {
        guard let rgba,
              rgba.count == width * height * 4,
              let provider = CGDataProvider(data: rgba as CFData),
              let image = CGImage(
                width: width, height: height,
                bitsPerComponent: 8, bitsPerPixel: 32,
                bytesPerRow: width * 4,
                space: CGColorSpaceCreateDeviceRGB(),
                bitmapInfo: CGBitmapInfo(rawValue:
                    CGImageAlphaInfo.last.rawValue),
                provider: provider, decode: nil,
                shouldInterpolate: false, intent: .defaultIntent)
        else { return nil }
        return UIImage(cgImage: image)
    }
}

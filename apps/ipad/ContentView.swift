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
    @StateObject private var gameAudio = GameAudioPlayer()
    @State private var isGameDataPanelVisible = false
    @State private var isTextureGalleryVisible = false
    @State private var joystickOffset = CGSize.zero
    @State private var lastCameraDrag: CGSize?
    /// Decoded UI textures by name, built once (never per frame).
    @State private var uiImages: [String: UIImage] = [:]
    @State private var uiLoadRequested: Set<String> = []
    @State private var showMainMenu = true
    @State private var menuPanel = ""
    @State private var showDebug = false
    @State private var showMap = false
    @State private var regionFlashUntil = Date.distantPast
    @State private var loadingSpin = false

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

    var body: some View {
        ZStack {
            PlayableGameView(textures: gameDataImporter.realTextures,
                             meshes: gameDataImporter.extractionStats.realMeshes,
                             scenes: gameDataImporter.extractionStats.scenes,
                             skeletonChunk: gameDataImporter.extractionStats.skeletonChunk,
                             femaleSkeletonChunk: gameDataImporter.extractionStats.femaleSkeletonChunk,
                             animationChunks: gameDataImporter.extractionStats.animationChunks,
                             roadChunk: gameDataImporter.extractionStats.roadChunk,
                             localizedChunks: gameDataImporter.extractionStats.localizedChunks,
                             catalog: gameDataImporter.extractionStats.cityCatalog,
                             cityStreamer: gameDataImporter.makeCityStreamer(),
                             input: input)
                .ignoresSafeArea()
                .gesture(cameraDragGesture)

            if !isLoading && !showMainMenu && !input.isPaused {
                gameHUD
            }

            if gameDataImporter.isScanning && !isLoading && !showMainMenu {
                rescanPill
            }

            if isLoading {
                loadingScreen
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
            if isGameDataPanelVisible {
                HStack {
                    Spacer()
                    GameDataImportPanel(
                        model: gameDataImporter,
                        isVisible: $isGameDataPanelVisible)
                }
            }
        }
        .task {
            gameDataImporter.startAutomaticallyIfNeeded()
            loadCoreUITextures()
        }
        .onChange(of: gameDataImporter.extractionStats.uiTextureEntryByName.count) { _, _ in
            loadCoreUITextures()
            loadMinimapTiles()
        }
        .onChange(of: input.districtName) { _, _ in
            regionFlashUntil = Date().addingTimeInterval(3.5)
            loadUITextures([regionTextureName])
        }
        .statusBarHidden(true)
        .persistentSystemOverlays(.hidden)
    }

    // MARK: - UI texture loading (cached, background decode)

    private func loadCoreUITextures() {
        loadUITextures([
            "LOADING_BACKGROUND_01", "SD_LOGO", "ICON_LOADING",
            "CCHAR_MAINMENU", "CCHAR_PAUSED",
            "BACKING_9SLICE_SLOTWIDE", "BACKING_9SLICE_SLOTEXTRAWIDE",
            "HUD_MINIMAP_OUTER_RING", "ICON_NORTH",
            "HUD_METERFILL", "HUD_METERSTROKE", "HUD_METERTATTOO",
            "ICON_GLOBAL_MONEY", "ICON_PAUSE_FACE",
            "ICON_PAUSE_POLICE", "ICON_PAUSE_TRIAD",
            "ICON_HUD_OBJECTIVEARROW",
            "ICON_GLOBAL_MINIMAP_MISSIONMARKER",
            "PAUSE_LOGO_POLICE_BLUR", "STICK_BACKING",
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
        guard let rgba = texture.rgbaData,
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

    private var loadingScreen: some View {
        TimelineView(.periodic(from: .now, by: 6)) { context in
            let tipIndex = Int(context.date.timeIntervalSince1970 / 6)
                % Self.loadingTips.count
            let tip = Self.loadingTips[tipIndex]
            ZStack {
                Color.black.ignoresSafeArea()
                if let background = uiImage("LOADING_BACKGROUND_01") {
                    background
                        .resizable()
                        .scaledToFill()
                        .ignoresSafeArea()
                        .overlay(Color.black.opacity(0.25).ignoresSafeArea())
                }
                VStack(alignment: .leading, spacing: 0) {
                    HStack(alignment: .top) {
                        if let logo = uiImage("SD_LOGO") {
                            logo.resizable().scaledToFit()
                                .frame(width: 170, height: 170)
                                .shadow(color: .black.opacity(0.7), radius: 12)
                        } else {
                            Text("SLEEPING DOGS")
                                .font(.system(size: 44, weight: .black))
                                .foregroundStyle(.white)
                        }
                        Spacer()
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
                        .frame(maxWidth: 720, alignment: .leading)
                        .padding(.top, 6)
                        .animation(.easeInOut, value: tipIndex)
                    HStack(alignment: .bottom, spacing: 18) {
                        VStack(alignment: .leading, spacing: 8) {
                            Text("\(locDE(0xC8821675, "WIRD GELADEN ..."))  \(Int(gameDataImporter.scanProgress * 100))% · \(gameDataImporter.scanStage)")
                                .font(.headline)
                                .foregroundStyle(.white)
                                .shadow(color: .black, radius: 4)
                            GeometryReader { geo in
                                ZStack(alignment: .leading) {
                                    Capsule().fill(.white.opacity(0.25))
                                    Capsule().fill(Color.orange)
                                        .frame(width: geo.size.width *
                                               max(0.02, gameDataImporter.scanProgress))
                                }
                            }
                            .frame(height: 8)
                            Text(gameDataImporter.status)
                                .font(.caption)
                                .foregroundStyle(.white.opacity(0.85))
                                .shadow(color: .black, radius: 3)
                                .lineLimit(2)
                        }
                        if let icon = uiImage("ICON_LOADING") {
                            icon.resizable().scaledToFit()
                                .frame(width: 56, height: 56)
                                .rotationEffect(.degrees(loadingSpin ? 360 : 0))
                                .animation(.linear(duration: 1.2)
                                    .repeatForever(autoreverses: false),
                                           value: loadingSpin)
                                .onAppear { loadingSpin = true }
                        } else {
                            ProgressView().tint(.orange)
                        }
                    }
                    .padding(.top, 22)
                    if gameDataImporter.isScanning {
                        Button("Abbrechen — ohne echte Assets spielen") {
                            gameDataImporter.cancelScan()
                        }
                        .font(.headline)
                        .padding(.horizontal, 18).padding(.vertical, 10)
                        .background(.red.opacity(0.85), in: Capsule())
                        .foregroundStyle(.white)
                        .padding(.top, 16)
                    }
                }
                .padding(36)
            }
        }
    }

    private var rescanPill: some View {
        VStack {
            HStack(spacing: 12) {
                ProgressView(value: gameDataImporter.scanProgress)
                    .frame(width: 160)
                Text("\(Int(gameDataImporter.scanProgress * 100))% \(gameDataImporter.scanStage)")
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

    private func menuBackground(blur: CGFloat) -> some View {
        ZStack {
            Color.black.ignoresSafeArea()
            if let background = uiImage("LOADING_BACKGROUND_01") {
                background
                    .resizable()
                    .scaledToFill()
                    .blur(radius: blur)
                    .ignoresSafeArea()
                    .overlay(Color.black.opacity(0.55).ignoresSafeArea())
            }
        }
    }

    private func menuSlot(_ title: String, highlighted: Bool = false,
                          action: @escaping () -> Void) -> some View {
        Button(action: action) {
            ZStack(alignment: .leading) {
                if let slot = uiImage(highlighted
                    ? "BACKING_9SLICE_SLOTEXTRAWIDE"
                    : "BACKING_9SLICE_SLOTWIDE") {
                    slot.resizable()
                        .frame(width: 440, height: 54)
                } else {
                    RoundedRectangle(cornerRadius: 10)
                        .fill(.black.opacity(0.55))
                        .overlay(RoundedRectangle(cornerRadius: 10)
                            .stroke(Color.orange.opacity(0.8), lineWidth: 1.5))
                        .frame(width: 440, height: 54)
                }
                Text(title)
                    .font(.title3.bold())
                    .foregroundStyle(highlighted
                        ? Color(red: 1, green: 0.75, blue: 0.35) : .white)
                    .padding(.leading, 30)
                    .shadow(color: .black, radius: 3)
            }
        }
        .buttonStyle(.plain)
    }

    private var mainMenu: some View {
        ZStack {
            menuBackground(blur: 7)
            HStack(alignment: .top, spacing: 30) {
                VStack(alignment: .leading, spacing: 14) {
                    if let cchar = uiImage("CCHAR_MAINMENU") {
                        cchar.resizable().scaledToFit()
                            .frame(width: 290, height: 145)
                    }
                    Text(locDE(0xE3DD3AEA, "HAUPTMENÜ"))
                        .font(.system(size: 36, weight: .black))
                        .foregroundStyle(.white)
                        .shadow(color: .black, radius: 5)
                    menuSlot(locDE(0x4DC3D370, "WEITERSPIELEN"),
                             highlighted: true) {
                        showMainMenu = false
                        menuPanel = ""
                    }
                    menuSlot(locDE(0xD1D8801D, "Neues Spiel")) {
                        showMainMenu = false
                        menuPanel = ""
                        input.storyPressed = true
                        DispatchQueue.main.asyncAfter(deadline: .now() + 0.15) {
                            input.storyPressed = false
                        }
                    }
                    menuSlot(locDE(0x73C6A835, "SPIEL LADEN")) {
                        isGameDataPanelVisible = true
                    }
                    menuSlot(locDE(0x57C6E5E0, "OPTIONEN")) {
                        menuPanel = menuPanel == "options" ? "" : "options"
                    }
                    menuSlot(locDE(0x02C2D888, "STATISTIK")) {
                        menuPanel = menuPanel == "stats" ? "" : "stats"
                    }
                    Spacer()
                    Text("Version \(engineVersion) · Build \(buildNumber) · \(milestoneName)")
                        .font(.caption)
                        .foregroundStyle(.white.opacity(0.8))
                    Text("Echte Assets aus deinen Spieldateien · Hong Kong")
                        .font(.caption)
                        .foregroundStyle(.white.opacity(0.65))
                }
                Spacer()
                VStack(alignment: .trailing, spacing: 18) {
                    if let logo = uiImage("SD_LOGO") {
                        logo.resizable().scaledToFit()
                            .frame(width: 260, height: 260)
                            .shadow(color: .black.opacity(0.7), radius: 14)
                    }
                    if menuPanel == "options" {
                        optionsPanel
                    } else if menuPanel == "stats" {
                        statsPanel
                    }
                    Spacer()
                }
            }
            .padding(36)
        }
    }

    private var optionsPanel: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text(locDE(0xE818D71D, "AUDIO-OPTIONEN"))
                .font(.headline).foregroundStyle(Color.orange)
            HStack(spacing: 10) {
                smallMenuButton("Musik (echt)") {
                    gameAudio.attach(folderURL: gameDataImporter.resolveGameFolderURL())
                    gameAudio.playMusic()
                }
                smallMenuButton("Wei-Stimme (echt)") {
                    gameAudio.attach(folderURL: gameDataImporter.resolveGameFolderURL())
                    gameAudio.playVoice()
                }
                smallMenuButton("SFX (echt)") {
                    gameAudio.attach(folderURL: gameDataImporter.resolveGameFolderURL())
                    gameAudio.playSfx()
                }
                smallMenuButton("Audio stoppen") { gameAudio.stopAll() }
            }
            Text(locDE(0x38F26389, "ANZEIGE-OPTIONEN"))
                .font(.headline).foregroundStyle(Color.orange)
            HStack(spacing: 10) {
                smallMenuButton(input.isNight ? "Tag" : "Nacht") {
                    input.isNight.toggle()
                }
                smallMenuButton("Texturen") { isTextureGalleryVisible = true }
                smallMenuButton("Game Data") { isGameDataPanelVisible = true }
                smallMenuButton("Diagnose") { showDebug.toggle() }
            }
        }
        .padding(18)
        .background(.black.opacity(0.6), in: RoundedRectangle(cornerRadius: 16))
    }

    private var statsPanel: some View {
        VStack(alignment: .leading, spacing: 6) {
            Text(locDE(0x02C2D888, "STATISTIK"))
                .font(.headline).foregroundStyle(Color.orange)
            Text("Echte Meshes: \(gameDataImporter.extractionStats.realMeshes.count)")
            Text("Echte Texturen: \(gameDataImporter.realTextures.count) (validiert \(gameDataImporter.realTextures.filter { $0.isValidated }.count))")
            Text("Diffuse zugeordnet: \(gameDataImporter.extractionStats.diffuseMapped)")
            Text("Stadt-Zellen: \(gameDataImporter.extractionStats.cityCatalog.scenes.count)")
            Text("HK$ \(input.money) · Wei HP \(Int(input.playerHealth))")
            Text(String(format: "FPS %.0f · Scale %.0f%%",
                        input.framesPerSecond, input.renderScale * 100))
        }
        .font(.callout)
        .foregroundStyle(.white)
        .padding(18)
        .background(.black.opacity(0.6), in: RoundedRectangle(cornerRadius: 16))
    }

    private func smallMenuButton(_ title: String,
                                 action: @escaping () -> Void) -> some View {
        Button(action: action) {
            Text(title)
                .font(.callout.bold())
                .foregroundStyle(.white)
                .padding(.horizontal, 14).padding(.vertical, 9)
                .background(.black.opacity(0.55), in: Capsule())
                .overlay(Capsule().stroke(Color.orange.opacity(0.7),
                                           lineWidth: 1))
        }
        .buttonStyle(.plain)
    }

    private var pauseMenu: some View {
        ZStack {
            Color.black.opacity(0.55).ignoresSafeArea()
            HStack(alignment: .top, spacing: 30) {
                VStack(alignment: .leading, spacing: 12) {
                    if let cchar = uiImage("CCHAR_PAUSED") {
                        cchar.resizable().scaledToFit()
                            .frame(width: 290, height: 145)
                    }
                    Text(locDE(0x7BF0A7FA, "PAUSE"))
                        .font(.system(size: 36, weight: .black))
                        .foregroundStyle(.white)
                        .shadow(color: .black, radius: 5)
                    // PauseMenu info row: mc_money / mc_face /
                    // mc_police / mc_triad in the original CFX.
                    HStack(spacing: 22) {
                        pauseInfo("ICON_GLOBAL_MONEY", "HK$ \(input.money)")
                        pauseInfo("ICON_PAUSE_FACE",
                                  "Ansehen \(Int(input.faceProgress * 100))%")
                        pauseInfo("ICON_PAUSE_POLICE",
                                  "HP \(Int(input.playerHealth))")
                        pauseInfo("ICON_PAUSE_TRIAD",
                                  String(format: "%.0f FPS",
                                         input.framesPerSecond))
                    }
                    .padding(.vertical, 4)
                    menuSlot(locDE(0x4DC3D370, "WEITERSPIELEN"),
                             highlighted: true) {
                        input.isPaused = false
                        menuPanel = ""
                    }
                    menuSlot(locDE(0x14BC6459, "KARTE")) {
                        showMap = true
                    }
                    menuSlot(locDE(0x52370A41, "MISSIONEN")) {
                        menuPanel = menuPanel == "missions" ? "" : "missions"
                    }
                    menuSlot(locDE(0x596BEACE, "UPGRADES")) {
                        menuPanel = menuPanel == "upgrades" ? "" : "upgrades"
                    }
                    menuSlot(locDE(0x57C6E5E0, "OPTIONEN")) {
                        menuPanel = menuPanel == "options" ? "" : "options"
                    }
                    menuSlot(locDE(0xE3DD3AEA, "HAUPTMENÜ")) {
                        input.isPaused = false
                        showMainMenu = true
                        menuPanel = ""
                    }
                    Spacer()
                }
                Spacer()
                VStack(alignment: .trailing, spacing: 18) {
                    if let crest = uiImage("PAUSE_LOGO_POLICE_BLUR") {
                        crest.resizable().scaledToFit()
                            .frame(width: 300, height: 300)
                            .opacity(0.85)
                    }
                    if menuPanel == "options" {
                        optionsPanel
                    } else if menuPanel == "missions" {
                        VStack(alignment: .leading, spacing: 8) {
                            Text(locDE(0x52370A41, "MISSIONEN"))
                                .font(.headline).foregroundStyle(Color.orange)
                            Text(input.missionText)
                                .foregroundStyle(.white)
                            Text("Ziel \(Int(simdLength(input.playerPosition, input.targetPosition))) m · \(input.districtName)")
                                .foregroundStyle(.white.opacity(0.85))
                        }
                        .padding(18)
                        .background(.black.opacity(0.6),
                                    in: RoundedRectangle(cornerRadius: 16))
                    } else if menuPanel == "upgrades" {
                        VStack(alignment: .leading, spacing: 8) {
                            Text(locDE(0x596BEACE, "UPGRADES"))
                                .font(.headline).foregroundStyle(Color.orange)
                            Text(locDE(0xF46A5CA2, "Triaden-Upgrades erhalten Sie durch die Erhöhung Ihrer Triadenstufe. Upgrades enthalten neue Angriffe und Boni."))
                                .foregroundStyle(.white)
                                .frame(maxWidth: 420, alignment: .leading)
                            Text("Ansehen: \(Int(input.faceProgress * 100))% · HP \(Int(input.playerHealth))")
                                .foregroundStyle(.white.opacity(0.85))
                        }
                        .padding(18)
                        .background(.black.opacity(0.6),
                                    in: RoundedRectangle(cornerRadius: 16))
                    }
                    Spacer()
                }
            }
            .padding(36)
        }
    }

    private func pauseInfo(_ icon: String, _ value: String) -> some View {
        HStack(spacing: 8) {
            if let image = uiImage(icon) {
                image.resizable().scaledToFit().frame(width: 40, height: 40)
            }
            Text(value)
                .font(.headline)
                .foregroundStyle(.white)
                .shadow(color: .black, radius: 3)
        }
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

    private var gameHUD: some View {
        VStack(spacing: 0) {
            HStack(alignment: .top, spacing: 14) {
                // Objective (top-left, original HUD)
                HStack(alignment: .top, spacing: 10) {
                    if let arrow = uiImage("ICON_HUD_OBJECTIVEARROW") {
                        arrow.resizable().scaledToFit()
                            .frame(width: 38, height: 38)
                    }
                    VStack(alignment: .leading, spacing: 2) {
                        Text(input.missionText)
                            .font(.headline)
                            .foregroundStyle(.white)
                            .shadow(color: .black, radius: 4)
                            .lineLimit(2)
                        Text("\(Int(simdLength(input.playerPosition, input.targetPosition))) m · \(input.districtName)")
                            .font(.callout.bold())
                            .foregroundStyle(Color(red: 0.55, green: 1, blue: 0.55))
                            .shadow(color: .black, radius: 4)
                        if input.counterPrompt {
                            Text("JETZT BLOCK = KONTER!")
                                .font(.headline)
                                .foregroundStyle(.red)
                                .shadow(color: .black, radius: 4)
                        }
                        if !input.enemyHealthText.isEmpty {
                            Text(input.enemyHealthText)
                                .font(.callout)
                                .foregroundStyle(.white.opacity(0.9))
                                .shadow(color: .black, radius: 4)
                        }
                    }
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
                // Money + pause (top-right)
                HStack(spacing: 12) {
                    HStack(spacing: 8) {
                        if let money = uiImage("ICON_GLOBAL_MONEY") {
                            money.resizable().scaledToFit()
                                .frame(width: 36, height: 36)
                        }
                        Text("HK$ \(input.money)")
                            .font(.title3.bold())
                            .foregroundStyle(.white)
                            .shadow(color: .black, radius: 4)
                    }
                    Button {
                        input.isPaused = true
                    } label: {
                        Image(systemName: "pause.fill")
                            .font(.title3.bold())
                            .foregroundStyle(.white)
                            .frame(width: 48, height: 48)
                            .background(.black.opacity(0.5), in: Circle())
                            .overlay(Circle().stroke(
                                Color.orange.opacity(0.8), lineWidth: 1.5))
                    }
                    Button {
                        showDebug.toggle()
                    } label: {
                        Image(systemName: "info.circle")
                            .font(.title3)
                            .foregroundStyle(.white.opacity(0.85))
                            .frame(width: 48, height: 48)
                            .background(.black.opacity(0.4), in: Circle())
                    }
                }
            }
            .padding(.horizontal, 20)
            .padding(.top, 14)

            if showDebug {
                HStack {
                    debugHUD
                    Spacer()
                }
                .padding(.horizontal, 20)
                .padding(.top, 8)
            }

            Spacer()

            HStack(alignment: .bottom, spacing: 16) {
                VStack(spacing: 10) {
                    minimap
                    joystick
                }
                Spacer()
                VStack(alignment: .trailing, spacing: 10) {
                    if !input.subtitleText.isEmpty {
                        Text(input.subtitleText)
                            .font(.headline)
                            .multilineTextAlignment(.center)
                            .padding(10)
                            .background(.black.opacity(0.7),
                                        in: RoundedRectangle(cornerRadius: 12))
                            .foregroundStyle(.white)
                    }
                    Text(input.infoText)
                        .font(.caption)
                        .multilineTextAlignment(.trailing)
                        .frame(maxWidth: 380, alignment: .trailing)
                        .padding(10)
                        .background(.black.opacity(0.55),
                                    in: RoundedRectangle(cornerRadius: 12))
                        .foregroundStyle(.white)
                    actionButtons
                }
            }
            .padding(20)
        }
    }

    private var actionButtons: some View {
        VStack(spacing: 10) {
            HStack(spacing: 10) {
                controlButton("Story", systemImage: "film.fill",
                              isActive: false) {
                    input.storyPressed = true
                    DispatchQueue.main.asyncAfter(deadline: .now() + 0.15) {
                        input.storyPressed = false
                    }
                }
                controlButton("Schlag", systemImage: "hand.raised.fill",
                              isActive: input.hitFlash) {
                    input.punchPressed = true
                    DispatchQueue.main.asyncAfter(deadline: .now() + 0.15) {
                        input.punchPressed = false
                    }
                }
                controlButton("Block", systemImage: "shield.fill",
                              isActive: input.blockPressed) {
                    input.blockPressed = true
                    DispatchQueue.main.asyncAfter(deadline: .now() + 0.5) {
                        input.blockPressed = false
                    }
                }
                controlButton("Ausweichen", systemImage: "figure.roll",
                              isActive: input.dodgePressed) {
                    input.dodgePressed = true
                    DispatchQueue.main.asyncAfter(deadline: .now() + 0.15) {
                        input.dodgePressed = false
                    }
                }
            }
            HStack(spacing: 10) {
                controlButton("Laufen", systemImage: "figure.run",
                              isActive: input.isRunning) {
                    input.isRunning.toggle()
                }
                controlButton(input.isDriving ? "Aussteigen" : "Einsteigen",
                              systemImage: "car.fill",
                              isActive: input.isDriving) {
                    input.interactPressed = true
                    DispatchQueue.main.asyncAfter(deadline: .now() + 0.15) {
                        input.interactPressed = false
                    }
                }
                controlButton("Stadt", systemImage: "building.2.fill") {
                    input.districtRequest += 1
                }
                controlButton("Springen", systemImage: "arrow.up.circle.fill") {
                    input.jumpPressed = true
                    DispatchQueue.main.asyncAfter(deadline: .now() + 0.15) {
                        input.jumpPressed = false
                    }
                }
            }
        }
    }

    // MARK: - Minimap (bottom-left, circular, health/face arcs)

    /// MMAP_CHIP world-map transform, fitted offline by template
    /// matching the per-cell MINIMAP_CELL textures (whose
    /// UIMinimapTile chunks carry exact world points) into the
    /// stitched 3328x2560 chip canvas: 8 cells, residual < 0.01 px.
    /// px = 0.66252*x + 1536.11, py = 1503.41 - 0.66267*y
    /// (1 map px = 1.509 m; a 256 px chip covers 386 m). The old
    /// 1 px = 1 m formula put Night Market in the harbour and the
    /// Ferry Terminal off-canvas (2.2 "empty minimap").
    private var playerMapPixel: (x: Float, y: Float) {
        (0.66252 * input.playerGamePosition.x + 1536.11,
         1503.41 - 0.66267 * input.playerGamePosition.y)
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
    /// clipped to the original circular ring. Health arc on the
    /// left (red), face arc on the right (yellow tattoo meter),
    /// as in the original HUD.
    private var minimap: some View {
        let size: CGFloat = 196
        let scale = size / 256
        let pixel = playerMapPixel
        let center = centerChip
        // Objective blip, clamped to the ring edge.
        // Objective blip: render-space delta (x east, z south)
        // in metres -> map px (0.6625 px/m) -> points.
        let objDX = CGFloat(input.targetPosition.x - input.playerPosition.x)
            * 0.6625 * scale
        let objDY = CGFloat(input.targetPosition.z - input.playerPosition.z)
            * 0.6625 * scale
        let objLength = max(1, sqrt(objDX * objDX + objDY * objDY))
        let objClamp = min(1, 78 / objLength)
        return ZStack {
            Circle()
                .fill(Color(red: 0.04, green: 0.09, blue: 0.16)
                    .opacity(0.9))
                .frame(width: size, height: size)
            ZStack {
                ForEach([-256, 0, 256], id: \.self) { dx in
                    ForEach([-256, 0, 256], id: \.self) { dy in
                        if let tile = uiImage(chipName(center.x + dx,
                                                       center.y + dy)) {
                            tile.resizable()
                                .interpolation(.medium)
                                .brightness(0.16)
                                .contrast(1.3)
                                .frame(width: size, height: size)
                                .offset(
                                    x: (CGFloat(center.x + dx) -
                                        (CGFloat(pixel.x) - 128)) * scale - size / 2,
                                    y: (CGFloat(center.y + dy) -
                                        (CGFloat(pixel.y) - 128)) * scale - size / 2)
                        }
                    }
                }
            }
            .frame(width: size, height: size)
            .clipShape(Circle())
            if let ring = uiImage("HUD_MINIMAP_OUTER_RING") {
                ring.resizable().frame(width: size, height: size)
            } else {
                Circle().stroke(.white.opacity(0.7), lineWidth: 3)
                    .frame(width: size, height: size)
            }
            if let north = uiImage("ICON_NORTH") {
                north.resizable().frame(width: 20, height: 20)
                    .offset(y: -size / 2 - 2)
            }
            if let marker = uiImage("ICON_GLOBAL_MINIMAP_MISSIONMARKER") {
                marker.resizable().scaledToFit()
                    .frame(width: 30, height: 30)
                    .offset(x: objDX * objClamp, y: objDY * objClamp)
            }
            // Wei, centre arrow rotated with the camera.
            Image(systemName: "location.north.fill")
                .font(.title3)
                .foregroundStyle(Color(red: 0.5, green: 1, blue: 0.5))
                .shadow(color: .black, radius: 3)
                .rotationEffect(.radians(Double(-input.cameraYaw)))
            // Health (left, mirrored red meter) / Face (right).
            meterArc(fraction: CGFloat(min(1, max(0, input.playerHealth / 100))),
                     mirrored: true, tint: Color(red: 1, green: 0.25, blue: 0.2))
                .offset(x: -size / 2 - 8)
            meterArc(fraction: CGFloat(min(1, max(0, input.faceProgress))),
                     mirrored: false, tint: nil)
                .offset(x: size / 2 + 8)
        }
        .frame(width: size + 56, height: size + 16)
        .onChange(of: center.x) { _, _ in loadMinimapTiles() }
        .onChange(of: center.y) { _, _ in loadMinimapTiles() }
        .onTapGesture { showMap = true }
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
                    smallMenuButton(locDE(0x75D554FE, "ZURÜCK")) {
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
                                    .brightness(0.16)
                                    .contrast(1.3)
                                    .frame(width: 256 * scale,
                                           height: 256 * scale)
                                    .offset(
                                        x: (CGFloat(center.x + dx) -
                                            (CGFloat(pixel.x) - 384)) * scale - size / 2 + 128 * scale,
                                        y: (CGFloat(center.y + dy) -
                                            (CGFloat(pixel.y) - 384)) * scale - size / 2 + 128 * scale)
                            }
                        }
                    }
                    Image(systemName: "location.north.fill")
                        .font(.title2)
                        .foregroundStyle(Color(red: 0.5, green: 1, blue: 0.5))
                        .shadow(color: .black, radius: 3)
                    if let north = uiImage("ICON_NORTH") {
                        north.resizable().frame(width: 24, height: 24)
                            .offset(y: -size / 2 + 20)
                    }
                }
                .frame(width: size, height: size)
                .clipShape(RoundedRectangle(cornerRadius: 18))
                .overlay(RoundedRectangle(cornerRadius: 18)
                    .stroke(Color.orange.opacity(0.8), lineWidth: 2))
                Text("\(input.districtName) · \(input.missionText) · Ziel \(Int(simdLength(input.playerPosition, input.targetPosition))) m")
                    .font(.headline)
                    .foregroundStyle(.white)
            }
            .padding(28)
        }
        .onAppear { loadMinimapTiles() }
    }

    // MARK: - Debug HUD (collapsed by default)

    private var debugHUD: some View {
        VStack(alignment: .leading, spacing: 4) {
            Text(gameDataImporter.extractionStats.cityCatalog.isComplete
                 ? "Sleeping Dogs — Hong Kong (ganze Stadt)"
                 : gameDataImporter.extractionStats.scenes.isEmpty
                 ? "Sleeping Dogs — Hong Kong Night Street"
                 : "Sleeping Dogs — North Point Night Market")
                .font(.headline)
            Text(milestoneName)
                .font(.caption)
            Text("Version \(engineVersion) · Build \(buildNumber)")
            Text(String(format: "FPS %.0f · Scale %.0f%%",
                        input.framesPerSecond, input.renderScale * 100))
            Text(String(format: "Position %.1f, %.1f",
                        input.playerPosition.x, input.playerPosition.z))
            Text("Real textures: \(gameDataImporter.realTextures.count) (validated \(gameDataImporter.realTextures.filter { $0.isValidated }.count)) · " +
                 "Real meshes: \(gameDataImporter.extractionStats.realMeshes.count) · " +
                 "Diffuse mapped: \(gameDataImporter.extractionStats.diffuseMapped)")
            Text("QCMP OK: \(gameDataImporter.extractionStats.qcmpSuccesses) · " +
                 "\(gameDataImporter.extractionStats.realVertices) verts")
            Text(characterLine)
            if !input.sceneMeshNames.isEmpty {
                Text(input.sceneMeshNames).lineLimit(2)
            }
            if !input.nearbyText.isEmpty {
                Text(input.nearbyText).lineLimit(1)
            }
            HStack(spacing: 10) {
                smallMenuButton("Texturen") { isTextureGalleryVisible = true }
                smallMenuButton("Game Data") { isGameDataPanelVisible = true }
                smallMenuButton("Audio: Musik") {
                    gameAudio.attach(folderURL: gameDataImporter.resolveGameFolderURL())
                    gameAudio.playMusic()
                }
                smallMenuButton("Audio stoppen") { gameAudio.stopAll() }
            }
        }
        .font(.system(.caption, design: .monospaced))
        .foregroundStyle(.white)
        .padding(12)
        .background(.black.opacity(0.65), in: RoundedRectangle(cornerRadius: 14))
        .frame(maxWidth: 560, alignment: .leading)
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

    private var joystick: some View {
        ZStack {
            if let backing = uiImage("STICK_BACKING") {
                backing.resizable().scaledToFit()
                    .frame(width: 150, height: 150)
                    .opacity(0.85)
            } else {
                Circle()
                    .fill(.black.opacity(0.35))
                    .frame(width: 150, height: 150)
                Circle()
                    .stroke(.white.opacity(0.6), lineWidth: 2)
                    .frame(width: 150, height: 150)
            }
            Circle()
                .fill(.white.opacity(0.85))
                .frame(width: 62, height: 62)
                .offset(joystickOffset)
        }
        .gesture(
            DragGesture(minimumDistance: 0)
                .onChanged { value in
                    let radius: CGFloat = 52
                    var dx = value.translation.width
                    var dy = value.translation.height
                    let length = sqrt(dx * dx + dy * dy)
                    if length > radius {
                        dx *= radius / length
                        dy *= radius / length
                    }
                    joystickOffset = CGSize(width: dx, height: dy)
                    input.joystick = CGVector(
                        dx: dx / radius, dy: dy / radius)
                }
                .onEnded { _ in
                    joystickOffset = .zero
                    input.joystick = .zero
                })
    }

    private func controlButton(
        _ title: String, systemImage: String,
        isActive: Bool = false,
        action: @escaping () -> Void) -> some View
    {
        Button(action: action) {
            VStack(spacing: 4) {
                Image(systemName: systemImage)
                    .font(.title2)
                Text(title)
                    .font(.caption.bold())
            }
            .foregroundStyle(.white)
            .frame(width: 84, height: 68)
            .background(isActive ? Color.orange.opacity(0.85)
                                 : Color.black.opacity(0.55),
                        in: RoundedRectangle(cornerRadius: 16))
            .overlay(RoundedRectangle(cornerRadius: 16)
                .stroke(Color.orange.opacity(isActive ? 0 : 0.45),
                        lineWidth: 1))
        }
    }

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

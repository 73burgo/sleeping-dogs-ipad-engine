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
    @StateObject private var gameAudio = GameAudioPlayer.shared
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
            gameAudio.attach(
                folderURL: gameDataImporter.resolveGameFolderURL())
        }
        .onChange(of: gameDataImporter.extractionStats.uiTextureEntryByName.count) { _, _ in
            loadCoreUITextures()
            loadMinimapTiles()
            // 2.5.0: gameplay audio hooks need the folder attached
            // before the first punch/footstep, not just on menu taps.
            gameAudio.attach(
                folderURL: gameDataImporter.resolveGameFolderURL())
        }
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
            gameAudio.playUiAccept()
            action()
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
                    .foregroundStyle(highlighted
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
                        menuSlot(locDE(0x4DC3D370, "WEITERSPIELEN"),
                                 metrics: metrics,
                                 highlighted: true) {
                            showMainMenu = false
                            menuPanel = ""
                        }
                        menuSlot(locDE(0xD1D8801D, "Neues Spiel"),
                                 metrics: metrics) {
                            showMainMenu = false
                            menuPanel = ""
                            input.storyPressed = true
                            DispatchQueue.main.asyncAfter(
                                deadline: .now() + 0.15) {
                                input.storyPressed = false
                            }
                        }
                        menuSlot(locDE(0x73C6A835, "SPIEL LADEN"),
                                 metrics: metrics) {
                            isGameDataPanelVisible = true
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

    private func optionsPanel(metrics: MenuMetrics) -> some View {
        // Two-column grid inside the panel width: the old
        // four-button HStacks were wider than the right column
        // and helped push the whole menu off screen.
        VStack(alignment: .leading, spacing: 10) {
            Text(locDE(0xE818D71D, "AUDIO-OPTIONEN"))
                .font(.headline).foregroundStyle(Color.orange)
            LazyVGrid(columns: [GridItem(.flexible()),
                                GridItem(.flexible())],
                      spacing: 10) {
                smallMenuButton("Musik", fill: true) {
                    gameAudio.attach(folderURL: gameDataImporter.resolveGameFolderURL())
                    gameAudio.playMusic()
                }
                smallMenuButton("Stimme", fill: true) {
                    gameAudio.attach(folderURL: gameDataImporter.resolveGameFolderURL())
                    gameAudio.playVoice()
                }
                smallMenuButton("SFX", fill: true) {
                    gameAudio.attach(folderURL: gameDataImporter.resolveGameFolderURL())
                    gameAudio.playSfx()
                }
                smallMenuButton("Audio aus", fill: true) { gameAudio.stopAll() }
            }
            Text(locDE(0x38F26389, "ANZEIGE-OPTIONEN"))
                .font(.headline).foregroundStyle(Color.orange)
            LazyVGrid(columns: [GridItem(.flexible()),
                                GridItem(.flexible())],
                      spacing: 10) {
                smallMenuButton(input.isNight ? "Tag" : "Nacht", fill: true) {
                    input.isNight.toggle()
                }
                smallMenuButton("Spieldaten", fill: true) {
                    isGameDataPanelVisible = true
                }
                smallMenuButton("Diagnose", fill: true) { showDebug.toggle() }
            }
        }
        .padding(18)
        .frame(width: metrics.panelWidth, alignment: .leading)
        .background(.black.opacity(0.6),
                    in: RoundedRectangle(cornerRadius: 16))
    }

    private func statsPanel(metrics: MenuMetrics) -> some View {
        // Player-facing stats only; mesh/texture/FPS counters
        // live in the Diagnose overlay, not in the menu.
        VStack(alignment: .leading, spacing: 8) {
            Text(locDE(0x02C2D888, "STATISTIK"))
                .font(.headline).foregroundStyle(Color.orange)
            statsRow("Geld", "HK$ \(input.money)")
            statsRow("Gesundheit", "\(Int(input.playerHealth))")
            statsRow("Ansehen",
                     "\(Int(input.faceProgress * 100)) %")
            statsRow("Stadtteil", input.districtName)
            statsRow("Mission", input.missionText)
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
            gameAudio.playCue(sound)
            action()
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
                        // PauseMenu info row: mc_money / mc_face /
                        // mc_police in the original CFX. Short
                        // values, pinned to the slot width so the
                        // row can never widen the left column.
                        HStack(spacing: 16) {
                            pauseInfo("ICON_GLOBAL_MONEY",
                                      "HK$ \(input.money)")
                            pauseInfo("ICON_PAUSE_FACE",
                                      "\(Int(input.faceProgress * 100)) %")
                            pauseInfo("ICON_PAUSE_POLICE",
                                      "HP \(Int(input.playerHealth))")
                            Spacer(minLength: 0)
                        }
                        .frame(width: metrics.slotWidth,
                               alignment: .leading)
                        .padding(.vertical, 2)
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
                            VStack(alignment: .leading, spacing: 8) {
                                Text(locDE(0x52370A41, "MISSIONEN"))
                                    .font(.headline)
                                    .foregroundStyle(Color.orange)
                                Text(input.missionText)
                                    .foregroundStyle(.white)
                                    .fixedSize(horizontal: false,
                                               vertical: true)
                                Text("Ziel \(Int(simdLength(input.playerPosition, input.targetPosition))) m · \(input.districtName)")
                                    .foregroundStyle(
                                        .white.opacity(0.85))
                            }
                            .padding(18)
                            .frame(width: metrics.panelWidth,
                                   alignment: .leading)
                            .background(
                                .black.opacity(0.6),
                                in: RoundedRectangle(
                                    cornerRadius: 16))
                        } else if menuPanel == "upgrades" {
                            VStack(alignment: .leading, spacing: 8) {
                                Text(locDE(0x596BEACE, "UPGRADES"))
                                    .font(.headline)
                                    .foregroundStyle(Color.orange)
                                Text(locDE(0xF46A5CA2, "Triaden-Upgrades erhalten Sie durch die Erhöhung Ihrer Triadenstufe. Upgrades enthalten neue Angriffe und Boni."))
                                    .foregroundStyle(.white)
                                    .fixedSize(horizontal: false,
                                               vertical: true)
                                Text("Ansehen: \(Int(input.faceProgress * 100))% · HP \(Int(input.playerHealth))")
                                    .foregroundStyle(
                                        .white.opacity(0.85))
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

    private func pauseInfo(_ icon: String, _ value: String) -> some View {
        HStack(spacing: 8) {
            if let image = uiImage(icon) {
                image.resizable().scaledToFit().frame(width: 34, height: 34)
            }
            Text(value)
                .font(.headline)
                .lineLimit(1)
                .minimumScaleFactor(0.75)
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
                    if !input.infoText.isEmpty {
                        Text(input.infoText)
                            .font(.caption)
                            .multilineTextAlignment(.trailing)
                            .frame(maxWidth: 380, alignment: .trailing)
                            .padding(10)
                            .background(.black.opacity(0.55),
                                        in: RoundedRectangle(cornerRadius: 12))
                            .foregroundStyle(.white)
                    }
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

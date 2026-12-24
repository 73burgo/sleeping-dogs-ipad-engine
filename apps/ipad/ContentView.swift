import SwiftUI

@_silgen_name("sdie_engine_name")
private func sdieEngineName() -> UnsafePointer<CChar>

@_silgen_name("sdie_engine_version")
private func sdieEngineVersion() -> UnsafePointer<CChar>

@_silgen_name("sdie_milestone_name")
private func sdieMilestoneName() -> UnsafePointer<CChar>

struct ContentView: View {
    @StateObject private var gameDataImporter = GameDataImportModel()
    @StateObject private var input = PlayableInputModel()
    @State private var isGameDataPanelVisible = false
    @State private var isTextureGalleryVisible = false
    @State private var joystickOffset = CGSize.zero
    @State private var lastCameraDrag: CGSize?
    @State private var minimapTile: RealTexturePreview?
    @State private var minimapTileName = ""
    @State private var hudRing: RealTexturePreview?
    @State private var hudNorth: RealTexturePreview?

    private var engineVersion: String {
        String(cString: sdieEngineVersion())
    }

    private var milestoneName: String {
        String(cString: sdieMilestoneName())
    }

    private var buildNumber: String {
        Bundle.main.object(forInfoDictionaryKey: "CFBundleVersion") as? String ?? "unknown"
    }

    var body: some View {
        ZStack {
            PlayableGameView(textures: gameDataImporter.realTextures,
                             meshes: gameDataImporter.extractionStats.realMeshes,
                             scenes: gameDataImporter.extractionStats.scenes,
                             skeletonChunk: gameDataImporter.extractionStats.skeletonChunk,
                             animationChunks: gameDataImporter.extractionStats.animationChunks,
                             roadChunk: gameDataImporter.extractionStats.roadChunk,
                             localizedChunks: gameDataImporter.extractionStats.localizedChunks,
                             catalog: gameDataImporter.extractionStats.cityCatalog,
                             cityStreamer: gameDataImporter.makeCityStreamer(),
                             input: input)
                .ignoresSafeArea()
                .gesture(cameraDragGesture)

            VStack {
                HStack(alignment: .top) {
                    hud
                    Spacer()
                    Button {
                        isTextureGalleryVisible.toggle()
                    } label: {
                        Label("Textures", systemImage: "photo.on.rectangle")
                            .font(.headline)
                            .padding(.horizontal, 14)
                            .padding(.vertical, 10)
                            .background(.regularMaterial, in: Capsule())
                    }
                    Button {
                        isGameDataPanelVisible.toggle()
                    } label: {
                        Label("Game Data", systemImage: "folder.badge.plus")
                            .font(.headline)
                            .padding(.horizontal, 14)
                            .padding(.vertical, 10)
                            .background(.regularMaterial, in: Capsule())
                    }
                }
                .padding(16)
                HStack {
                    Spacer()
                    minimap
                        .padding(.trailing, 16)
                }
                Spacer()
                HStack(alignment: .bottom) {
                    joystick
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
                            .frame(maxWidth: 360, alignment: .trailing)
                            .padding(10)
                            .background(.black.opacity(0.55),
                                        in: RoundedRectangle(cornerRadius: 12))
                            .foregroundStyle(.white)
                        HStack(spacing: 12) {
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
                .padding(20)
            }

            // No knockoff city: until real Sleeping Dogs meshes are
            // loaded, show a loading screen with progress + cancel.
            // The UI stays reactive; from the second start the cache
            // makes this instant.
            if gameDataImporter.extractionStats.realMeshes.isEmpty &&
                (gameDataImporter.isScanning || gameDataImporter.result == nil) {
                ZStack {
                    Color.black.opacity(0.88).ignoresSafeArea()
                    VStack(spacing: 16) {
                        Text("SLEEPING DOGS")
                            .font(.system(size: 44, weight: .black))
                            .foregroundStyle(.white)
                        Text("Echte Assets werden aus deinen Spieldateien geladen")
                            .foregroundStyle(.white.opacity(0.85))
                        ProgressView(value: gameDataImporter.scanProgress)
                            .frame(width: 420)
                            .tint(.orange)
                        Text("\(Int(gameDataImporter.scanProgress * 100))% · \(gameDataImporter.scanStage)")
                            .font(.headline).foregroundStyle(.white)
                        Text(gameDataImporter.status)
                            .font(.caption).foregroundStyle(.white.opacity(0.75))
                            .multilineTextAlignment(.center)
                            .frame(maxWidth: 560)
                        if gameDataImporter.isScanning {
                            Button("Abbrechen — ohne echte Assets spielen") {
                                gameDataImporter.cancelScan()
                            }
                            .font(.headline)
                            .padding(.horizontal, 18).padding(.vertical, 10)
                            .background(.red.opacity(0.85), in: Capsule())
                            .foregroundStyle(.white)
                        }
                    }
                    .padding(28)
                }
            } else if gameDataImporter.isScanning {
                // Rescan pill: game (with real meshes) stays playable.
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
        }
        .statusBarHidden(true)
        .persistentSystemOverlays(.hidden)
    }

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
                                    if let image = uiImage(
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

    private func uiImage(rgba: Data?, width: Int, height: Int) -> UIImage? {
        guard let rgba,
              rgba.count == width * height * 4,
              let provider = CGDataProvider(data: rgba as CFData),
              let image = CGImage(
                width: width, height: height,
                bitsPerComponent: 8, bitsPerPixel: 32,
                bytesPerRow: width * 4,
                space: CGColorSpaceCreateDeviceRGB(),
                bitmapInfo: CGBitmapInfo(rawValue:
                    CGImageAlphaInfo.last.rawValue), // straight alpha: ring was white
                provider: provider, decode: nil,
                shouldInterpolate: false, intent: .defaultIntent)
        else { return nil }
        return UIImage(cgImage: image)
    }

    private var hud: some View {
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
            Text("Wei HP \(Int(input.playerHealth))\(input.enemyHealthText.isEmpty ? "" : " · \(input.enemyHealthText)")\(input.counterPrompt ? " · JETZT BLOCK = KONTER!" : "")")
                .foregroundStyle(input.counterPrompt ? .red : .white)
            Text("Mission: \(input.missionText) · Ziel \(Int(simdLength(input.playerPosition, input.targetPosition))) m · HK$ \(input.money)")
            Text(characterLine)
            if !input.sceneMeshNames.isEmpty {
                Text(input.sceneMeshNames).lineLimit(2)
            }
            if !input.nearbyText.isEmpty {
                Text(input.nearbyText).lineLimit(1)
            }
            if let first = gameDataImporter.realTextures.first {
                Text("First: \(first.archivePath) #\(first.entryIndex) " +
                     "\(first.width)×\(first.height) \(first.format)")
                    .lineLimit(1)
            }
            Text("Stick bewegen · Kamera folgt Wei wie im Original")
                .font(.caption2)
        }
        .font(.system(.caption, design: .monospaced))
        .foregroundStyle(.white)
        .padding(12)
        .background(.black.opacity(0.55), in: RoundedRectangle(cornerRadius: 14))
        .frame(maxWidth: 520, alignment: .leading)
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

    /// Real minimap (1.9.0): MMAP_CHIP tiles from UI.big, decoded
    /// on demand for the tile under the player. Mapping verified
    /// offline against the assembled world map: px = x + 1664,
    /// py = 1280 - y, 1 px = 1 m, tiles are 256 m squares.
    private var minimapChipName: String {
        let px = input.playerGamePosition.x + 1664
        let py = 1280 - input.playerGamePosition.y
        let chipX = Int(max(0, min(3072, (px / 256).rounded(.down) * 256)))
        let chipY = Int(max(0, min(2304, (py / 256).rounded(.down) * 256)))
        return "MMAP_CHIP_\(chipX)_\(chipY)_WORLDMAP"
    }

    private func uiTextureImage(
        _ texture: RealTexturePreview?) -> UIImage?
    {
        guard let texture else { return nil }
        return uiImage(rgba: texture.rgbaData, width: texture.width,
                       height: texture.height)
    }

    private var minimap: some View {
        // Player position inside the current 256 m tile, scaled to
        // the 150 pt minimap.
        let px = input.playerGamePosition.x + 1664
        let py = 1280 - input.playerGamePosition.y
        let localX = px - (px / 256).rounded(.down) * 256
        let localY = py - (py / 256).rounded(.down) * 256
        let scale: CGFloat = 150 / 256
        return ZStack {
            RoundedRectangle(cornerRadius: 12)
                .fill(.black.opacity(0.55))
                .frame(width: 150, height: 150)
            if let tile = minimapTile,
               let image = uiImage(rgba: tile.rgbaData,
                                   width: tile.width,
                                   height: tile.height) {
                Image(uiImage: image)
                    .resizable()
                    .interpolation(.none)
                    .frame(width: 150, height: 150)
                    .clipShape(RoundedRectangle(cornerRadius: 12))
                    .opacity(0.95)
            }
            if let ring = uiTextureImage(hudRing) {
                Image(uiImage: ring)
                    .resizable()
                    .frame(width: 150, height: 150)
                    .opacity(0.9)
            }
            if let north = uiTextureImage(hudNorth) {
                Image(uiImage: north)
                    .resizable()
                    .frame(width: 18, height: 18)
                    .offset(y: -62)
            }
            Circle().fill(.green).frame(width: 11, height: 11)
                .overlay(Circle().stroke(.white, lineWidth: 2))
                .offset(x: (CGFloat(localX) - 128) * scale,
                        y: (CGFloat(localY) - 128) * scale)
        }
        .frame(width: 150, height: 150)
        .clipped()
        .onChange(of: minimapChipName) { _, chipName in
            loadMinimapTile(chipName)
        }
        .onAppear { loadMinimapTile(minimapChipName) }
    }

    private func loadMinimapTile(_ chipName: String) {
        guard chipName != minimapTileName else { return }
        minimapTileName = chipName
        guard let decoder = gameDataImporter.makeUITextureDecoder()
        else { return }
        let needRing = hudRing == nil
        let needNorth = hudNorth == nil
        DispatchQueue.global(qos: .utility).async {
            let tile = decoder(chipName)
            let ring = needRing ? decoder("HUD_MINIMAP_OUTER_RING") : nil
            let north = needNorth ? decoder("ICON_NORTH") : nil
            DispatchQueue.main.async {
                if minimapTileName == chipName, let tile {
                    minimapTile = tile
                }
                if let ring { hudRing = ring }
                if let north { hudNorth = north }
            }
        }
    }

    private var joystick: some View {
        ZStack {
            Circle()
                .fill(.black.opacity(0.35))
                .frame(width: 150, height: 150)
            Circle()
                .stroke(.white.opacity(0.6), lineWidth: 2)
                .frame(width: 150, height: 150)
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
            .frame(width: 84, height: 72)
            .background(isActive ? Color.orange.opacity(0.85)
                                 : Color.black.opacity(0.55),
                        in: RoundedRectangle(cornerRadius: 16))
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

}

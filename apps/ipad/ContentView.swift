import SwiftUI

@_silgen_name("sdie_engine_name")
private func sdieEngineName() -> UnsafePointer<CChar>

@_silgen_name("sdie_engine_version")
private func sdieEngineVersion() -> UnsafePointer<CChar>

@_silgen_name("sdie_milestone_name")
private func sdieMilestoneName() -> UnsafePointer<CChar>

struct ContentView: View {
    @StateObject private var performance = PerformanceModel()
    @StateObject private var gameDataImporter = GameDataImportModel()
    @State private var isGameDataPanelVisible = true

    private var engineName: String {
        String(cString: sdieEngineName())
    }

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
        ZStack(alignment: .topLeading) {
            MetalTestView(performance: performance)
                .ignoresSafeArea()

            VStack(alignment: .leading, spacing: 6) {
                Text(engineName)
                    .font(.headline)
                Text(milestoneName)
                    .font(.subheadline)
                Text("Version \(engineVersion) · Build \(buildNumber)")
                Text("GPU: \(performance.gpuName)")
                Text(String(format: "FPS: %.1f · Frame: %.2f ms", performance.framesPerSecond, performance.frameTimeMilliseconds))
                Text(String(format: "CPU: %.2f ms · GPU: %.2f ms", performance.cpuTimeMilliseconds, performance.gpuTimeMilliseconds))
                Text(String(format: "Drawable: %.0f × %.0f · Scale: %.0f%%", performance.drawableWidth, performance.drawableHeight, performance.renderScale * 100.0))
                Text("Vertices: \(performance.vertexCount) · Draw calls: \(performance.drawCallCount)")
                Text("Cells: \(performance.loadedCellCount) · LOD near/mid/far: \(performance.nearCellCount)/\(performance.mediumCellCount)/\(performance.farCellCount)")
                Text("Target cell: \(performance.targetCell) · Time: \(performance.timeOfDay) · Weather: \(performance.weather)")
                Text("1 finger: orbit · 2 fingers: move · Pinch: zoom")
                Text("Double-tap: reset · Triple-tap: weather · Hold: day/night")
            }
            .font(.system(.body, design: .monospaced))
            .foregroundStyle(.white)
            .padding(16)
            .background(.black.opacity(0.55), in: RoundedRectangle(cornerRadius: 14))
            .padding(20)

            VStack {
                Spacer()
                HStack(alignment: .bottom) {
                    VStack(alignment: .leading, spacing: 6) {
                        if let preview = gameDataImporter.realTexture {
                            RealTexturePreviewView(preview: preview)
                                .frame(width: 420, height: 300)
                                .clipShape(RoundedRectangle(cornerRadius: 12))
                            Text("REAL TEXTURE · \(preview.archivePath) · entry \(preview.entryIndex)")
                            Text("\(preview.hashHex) · \(preview.width)×\(preview.height) · \(preview.format)")
                        } else {
                            Text(gameDataImporter.textureSearchStatus)
                                .frame(maxWidth: 460, alignment: .leading)
                        }
                    }
                    .font(.system(.caption, design: .monospaced))
                    .foregroundStyle(.white)
                    .padding(12)
                    .background(.black.opacity(0.65), in: RoundedRectangle(cornerRadius: 14))
                    Spacer()
                }
                .padding(20)
            }

            if isGameDataPanelVisible {
                HStack {
                    Spacer()
                    GameDataImportPanel(
                        model: gameDataImporter,
                        isVisible: $isGameDataPanelVisible)
                }
            } else {
                HStack {
                    Spacer()
                    Button {
                        isGameDataPanelVisible = true
                    } label: {
                        Label("Game Data", systemImage: "folder.badge.plus")
                            .font(.headline)
                            .padding(.horizontal, 14)
                            .padding(.vertical, 10)
                            .background(.regularMaterial, in: Capsule())
                    }
                    .padding(20)
                }
            }
        }
        // No SwiftUI sheet/fileImporter here: GameDataImportModel presents
        // UIDocumentPickerViewController imperatively from the topmost view
        // controller, which proved more reliable on Burhan's iPad.
        .task {
            gameDataImporter.startAutomaticallyIfNeeded()
        }
        .statusBarHidden(true)
        .persistentSystemOverlays(.hidden)
    }
}

import SwiftUI

@_silgen_name("sdie_engine_name")
private func sdieEngineName() -> UnsafePointer<CChar>

@_silgen_name("sdie_engine_version")
private func sdieEngineVersion() -> UnsafePointer<CChar>

@_silgen_name("sdie_milestone_name")
private func sdieMilestoneName() -> UnsafePointer<CChar>

struct ContentView: View {
    @StateObject private var performance = PerformanceModel()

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
                Text(String(format: "Drawable: %.0f × %.0f", performance.drawableWidth, performance.drawableHeight))
            }
            .font(.system(.body, design: .monospaced))
            .foregroundStyle(.white)
            .padding(16)
            .background(.black.opacity(0.55), in: RoundedRectangle(cornerRadius: 14))
            .padding(20)
        }
        .statusBarHidden(true)
        .persistentSystemOverlays(.hidden)
    }
}

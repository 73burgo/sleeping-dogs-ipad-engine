import SwiftUI

@main
struct SleepingDogsIPadApp: App {
    init() {
        // Force the Files-app folder to appear: iOS hides empty app
        // Documents folders, so create a real file on first launch.
        if let docs = FileManager.default.urls(
            for: .documentDirectory, in: .userDomainMask).first {
            let marker = docs.appendingPathComponent(
                "SleepingDogs-Ordner-hier-einfuegen.txt")
            if !FileManager.default.fileExists(atPath: marker.path) {
                try? "Kopiere deinen SleepingDogs-Ordner in diesen SD-Engine-Ordner."
                    .write(to: marker, atomically: true, encoding: .utf8)
            }
        }
    }
    var body: some Scene {
        WindowGroup { ContentView() }
    }
}

import Foundation
import SwiftUI
import UIKit
import UniformTypeIdentifiers

@_silgen_name("sdie_game_data_category")
private func sdieGameDataCategory(_ relativePath: UnsafePointer<CChar>) -> Int32

struct GameDataFileItem: Identifiable, Sendable, Codable {
    var id: String { relativePath }
    let relativePath: String
    let sizeBytes: Int64
    let category: String
}

struct GameDataCategoryItem: Identifiable, Sendable, Codable {
    var id: String { name }
    let name: String
    let fileCount: Int
    let sizeBytes: Int64
}

struct BixEntryDiagnostic: Identifiable, Sendable, Codable {
    var id: Int { index }
    let index: Int
    let rawWords: [UInt32]
    let hashHex: String
    let payloadOffsetWords: UInt32
    let payloadOffsetBytes: UInt64
    let compressedLength1: UInt32
    let compressedLength2: UInt32
    let compressedLengthBytes: UInt64
    let unknown: UInt32
    let decompressedLength: UInt32
    let payloadRangeWithinBig: Bool?
}

struct BixDiagnostic: Sendable, Codable {
    let archiveName: String
    let declaredEntryCount: UInt32
    let parsedEntryCount: Int
    let storedEntryCount: Int
    let directoryBytes: UInt64
    let trailingBytes: Int64
    let pairedBigPath: String?
    let pairedBigSizeBytes: Int64?
    let entriesOutsideBig: Int
    let duplicateHashEntries: Int
    let zeroCompressedLengthEntries: Int
    let zeroDecompressedLengthEntries: Int
    let firstEntries: [BixEntryDiagnostic]
    let warnings: [String]
    let error: String?
}

struct GameDataHeaderProbe: Identifiable, Sendable, Codable {
    var id: String { relativePath }
    let relativePath: String
    let detail: String
    let isValid: Bool?
    let bix: BixDiagnostic?
}

struct GameDataScanResult: Sendable, Codable {
    let folderName: String
    let edition: String
    let totalFiles: Int
    let totalSizeBytes: Int64
    let categories: [GameDataCategoryItem]
    let largestFiles: [GameDataFileItem]
    let missingCoreFiles: [String]
    let warnings: [String]
    let languagePackages: [String]
    let optionalFilesPresent: [String]
    let notes: [String]
    let germanVersionLikely: Bool
    let headerProbes: [GameDataHeaderProbe]
    let files: [GameDataFileItem]
    let truncatedFileList: Bool
}

@MainActor
final class GameDataImportModel: ObservableObject {
    @Published var isImporterPresented = false
    @Published var isScanning = false
    @Published var status = "No game folder selected yet."
    @Published var errorMessage: String?
    @Published var result: GameDataScanResult?
    @Published var selectedFolderName: String?

    private let bookmarkKey = "sleepingDogsGameDataFolderBookmark"
    private var selectedFolderURL: URL?
    private var selectedSecurityScopedURL: URL?
    private var didRestoreBookmark = false

    // UIDocumentPickerViewController keeps its delegate weakly. These strong
    // references are the picker's lifetime guarantee until selection,
    // cancellation or dismissal has been delivered back to the model.
    private var activePickerDelegate: GameDataDocumentPickerDelegate?
    private var activePickerViewController: UIDocumentPickerViewController?

    private enum PickerMode {
        case folder
        case executableFile

        var contentTypes: [UTType] {
            switch self {
            case .folder:
                return [.folder]
            case .executableFile:
                // HKShip.exe has no registered UTType on iPadOS. `.data`
                // (with `.item` as a broad fallback) makes arbitrary files
                // selectable; the model validates the chosen name itself.
                return [.data, .item]
            }
        }

        var openingStatus: String {
            switch self {
            case .folder:
                return "Opening folder picker… Choose the SleepingDogs folder itself, then tap Open."
            case .executableFile:
                return "Opening file picker… Choose HKShip.exe inside the SleepingDogs folder."
            }
        }

        var cancellationStatus: String {
            switch self {
            case .folder:
                return "Folder selection cancelled. Try Select PC folder, Select HKShip.exe or Scan app folder."
            case .executableFile:
                return "HKShip.exe selection cancelled. Try Select HKShip.exe again or use Scan app folder."
            }
        }
    }

    func restoreSavedFolderIfNeeded() {
        guard !didRestoreBookmark else { return }
        didRestoreBookmark = true
        guard let bookmark = UserDefaults.standard.data(forKey: bookmarkKey) else { return }

        do {
            var isStale = false
            let url = try URL(
                resolvingBookmarkData: bookmark,
                options: [.withoutUI],
                relativeTo: nil,
                bookmarkDataIsStale: &isStale)
            selectedFolderURL = url
            selectedSecurityScopedURL = url
            selectedFolderName = url.lastPathComponent
            status = isStale
                ? "Saved folder bookmark is stale; rescanning to verify access."
                : "Restored saved game folder; rescanning."
            scan(url: url, saveBookmark: isStale)
        } catch {
            errorMessage = "The saved game folder could not be restored: \(error.localizedDescription)"
            status = "Please select the Sleeping Dogs PC folder again."
        }
    }

    func presentFolderPicker() {
        presentPicker(mode: .folder)
    }

    func presentExecutablePicker() {
        presentPicker(mode: .executableFile)
    }

    /// Presents the document picker imperatively from the topmost view
    /// controller of the active window scene. The previous SwiftUI `.sheet`
    /// nesting could leave the picker visible but unable to deliver a
    /// selection on Burhan's iPad, so presentation is deliberately not
    /// driven by a SwiftUI binding any more.
    private func presentPicker(mode: PickerMode) {
        guard !isImporterPresented, activePickerDelegate == nil else {
            status = "A file or folder picker is already open."
            return
        }
        guard !isScanning else {
            status = "A scan is already running. Please wait for it to finish."
            return
        }
        guard let presenter = Self.topmostViewController() else {
            errorMessage = "No active iPad window was found for the picker. Please bring SD Engine to the foreground and try again."
            status = "Picker could not be opened."
            return
        }
        guard !(presenter is UIDocumentPickerViewController) else {
            status = "A file or folder picker is already open."
            return
        }

        errorMessage = nil
        status = mode.openingStatus

        let picker = GameDataDocumentPickerViewController(
            forOpeningContentTypes: mode.contentTypes,
            asCopy: false)
        picker.allowsMultipleSelection = false
        picker.shouldShowFileExtensions = true
        picker.modalPresentationStyle = .formSheet

        let delegate = GameDataDocumentPickerDelegate { [weak self] result in
            guard let self else { return }
            self.handlePickerResult(result, mode: mode)
        }
        picker.delegate = delegate
        picker.presentationController?.delegate = delegate

        // Retain both objects before presenting. The picker delegate is
        // weak, and the model must also be able to clear its state if
        // presentation itself fails.
        activePickerDelegate = delegate
        activePickerViewController = picker
        isImporterPresented = true

        presenter.present(picker, animated: true) { [weak self, weak presenter, weak picker] in
            // UIKit invokes this on the main thread; hop explicitly so the
            // MainActor-isolated model state is only touched on the main
            // actor regardless of SDK isolation annotations.
            DispatchQueue.main.async {
                MainActor.assumeIsolated {
                    guard let self else { return }
                    // `present` has no error return. Verify that UIKit
                    // really put this picker on screen; otherwise release
                    // the retained objects and tell the user instead of
                    // leaving a dead button state.
                    guard let presenter, let picker,
                          presenter.presentedViewController === picker else {
                        self.activePickerDelegate = nil
                        self.activePickerViewController = nil
                        self.isImporterPresented = false
                        self.errorMessage = "iPadOS did not present the picker. Please try Select HKShip.exe or Scan app folder."
                        self.status = "Picker could not be opened."
                        return
                    }
                    self.status = mode.openingStatus
                }
            }
        }
    }

    private func handlePickerResult(
        _ importResult: Result<[URL], Error>,
        mode: PickerMode
    ) {
        // The delegate has delivered its one terminal callback, so the
        // strong references can now be released.
        activePickerDelegate = nil
        activePickerViewController = nil
        isImporterPresented = false

        switch importResult {
        case .success(let urls):
            guard let url = urls.first else {
                errorMessage = "The picker did not return a selection. Please try again."
                status = "Selection did not return a file or folder."
                return
            }
            switch mode {
            case .folder:
                selectedFolderURL = url
                selectedSecurityScopedURL = url
                selectedFolderName = url.lastPathComponent
                errorMessage = nil
                status = "Folder selected: \(url.lastPathComponent). Starting scan…"
                scan(url: url, saveBookmark: true, securityScopedURL: url)
            case .executableFile:
                handleExecutableSelection(url)
            }
        case .failure(let error):
            let cocoaError = error as NSError
            if cocoaError.domain == NSCocoaErrorDomain && cocoaError.code == NSUserCancelledError {
                errorMessage = nil
                status = mode.cancellationStatus
            } else {
                errorMessage = "Selection failed: \(error.localizedDescription)"
                status = "Selection failed. Try another import option below."
            }
        }
    }

    private func handleExecutableSelection(_ fileURL: URL) {
        let parentURL = fileURL.deletingLastPathComponent()
        errorMessage = nil
        status = "File selected: \(fileURL.lastPathComponent). Checking access to its folder \(parentURL.lastPathComponent)…"

        // iPadOS may grant security-scoped access to the selected file only,
        // not to its parent folder. Probe the parent while the file scope is
        // active; the scan itself also keeps the file scope open. If the
        // parent cannot be listed, say so plainly and point at the app-folder
        // fallback instead of silently scanning nothing.
        let didStartFileAccess = fileURL.startAccessingSecurityScopedResource()
        let didStartParentAccess = parentURL.startAccessingSecurityScopedResource()
        defer {
            if didStartParentAccess {
                parentURL.stopAccessingSecurityScopedResource()
            }
            if didStartFileAccess {
                fileURL.stopAccessingSecurityScopedResource()
            }
        }

        do {
            let parentContents = try FileManager.default.contentsOfDirectory(
                at: parentURL,
                includingPropertiesForKeys: nil,
                options: [.skipsHiddenFiles])
            let names = Set(parentContents.map { $0.lastPathComponent.lowercased() })
            guard names.contains(fileURL.lastPathComponent.lowercased()) else {
                errorMessage = "The selected file was not found in its parent folder listing. Please select HKShip.exe again or use Scan app folder."
                status = "Could not verify the SleepingDogs folder from the selected file."
                return
            }
        } catch {
            errorMessage = "iPadOS gave access to \(fileURL.lastPathComponent) only, not to the whole \(parentURL.lastPathComponent) folder (\(error.localizedDescription)). Copy or move the SleepingDogs folder into the SD Engine folder in the Files app, then tap Scan app folder."
            status = "Only the selected file is accessible; the game folder is not."
            return
        }

        selectedFolderURL = parentURL
        selectedSecurityScopedURL = fileURL
        selectedFolderName = parentURL.lastPathComponent
        status = "HKShip.exe found. Scanning its folder \(parentURL.lastPathComponent)…"
        // Do not bookmark the parent: the grant may cover only the file.
        scan(url: parentURL, saveBookmark: false, securityScopedURL: fileURL)
    }

    /// Fallback that needs no picker at all: the app's Documents folder is
    /// exposed in the Files app (see Info.plist), so Burhan can copy or move
    /// `SleepingDogs` into the SD Engine folder there and scan it in place.
    func scanAppFolder() {
        guard !isImporterPresented, activePickerDelegate == nil else {
            status = "Close the picker before scanning the app folder."
            return
        }
        guard !isScanning else {
            status = "A scan is already running. Please wait for it to finish."
            return
        }
        guard let documentsURL = FileManager.default.urls(
            for: .documentDirectory,
            in: .userDomainMask).first else {
            errorMessage = "The SD Engine documents folder could not be found."
            status = "App folder scan could not start."
            return
        }

        errorMessage = nil
        status = "Checking the SD Engine app folder for SleepingDogs…"

        let fileManager = FileManager.default
        let nestedURL = documentsURL.appendingPathComponent("SleepingDogs", isDirectory: true)
        var nestedIsDirectory: ObjCBool = false
        if fileManager.fileExists(atPath: nestedURL.path, isDirectory: &nestedIsDirectory),
           nestedIsDirectory.boolValue {
            selectedFolderURL = nestedURL
            selectedSecurityScopedURL = nil
            selectedFolderName = nestedURL.lastPathComponent
            status = "Found SleepingDogs in the SD Engine app folder. Starting scan…"
            scan(url: nestedURL, saveBookmark: false)
            return
        }

        // Also accept the game files copied directly into Documents.
        let directNames = (try? fileManager.contentsOfDirectory(
            at: documentsURL,
            includingPropertiesForKeys: nil,
            options: [.skipsHiddenFiles]))?
            .map { $0.lastPathComponent.lowercased() } ?? []
        let directMarkers: Set<String> = ["hkship.exe", "game.big", "global.big", "seekfreeboot.big"]
        if !directMarkers.isDisjoint(with: Set(directNames)) {
            selectedFolderURL = documentsURL
            selectedSecurityScopedURL = nil
            selectedFolderName = documentsURL.lastPathComponent
            status = "Found game files directly in the SD Engine app folder. Starting scan…"
            scan(url: documentsURL, saveBookmark: false)
            return
        }

        errorMessage = "No SleepingDogs folder was found in the SD Engine app folder. In the Files app, copy or move your SleepingDogs folder into the SD Engine folder, then tap Scan app folder again."
        status = "SleepingDogs was not found in the app folder yet."
    }

    func rescan() {
        guard let selectedFolderURL else {
            presentFolderPicker()
            return
        }
        scan(
            url: selectedFolderURL,
            saveBookmark: false,
            securityScopedURL: selectedSecurityScopedURL)
    }

    @MainActor
    private static func topmostViewController() -> UIViewController? {
        let scenes = UIApplication.shared.connectedScenes
            .compactMap { $0 as? UIWindowScene }
        // Prefer the foreground-active scene; fall back to any scene with a
        // key/visible window so a transient activation state cannot strand
        // the picker.
        let orderedScenes = scenes.sorted { lhs, rhs in
            lhs.activationState == .foregroundActive &&
                rhs.activationState != .foregroundActive
        }
        for scene in orderedScenes {
            let windows = scene.windows.filter { !$0.isHidden && $0.alpha > 0 }
            let window = windows.first(where: \.isKeyWindow) ?? windows.first
            guard var top = window?.rootViewController else { continue }
            while true {
                if let presented = top.presentedViewController {
                    top = presented
                } else if let navigation = top as? UINavigationController,
                          let visible = navigation.visibleViewController {
                    top = visible
                } else if let tab = top as? UITabBarController,
                          let selected = tab.selectedViewController {
                    top = selected
                } else {
                    break
                }
            }
            return top
        }
        return nil
    }

    var diagnosticReportText: String? {
        guard let result else { return nil }
        var lines: [String] = [
            "Sleeping Dogs game-data diagnostic report",
            "Generated by SD Engine 0.5.3 (build 8)",
            "Contains file names, sizes and BIX directory metadata only; no asset contents.",
            "",
            "Folder: \(result.folderName)",
            "Detected edition: \(result.edition)",
            "Files: \(result.totalFiles)",
            "Total bytes: \(result.totalSizeBytes)",
            "",
            "Categories:",
        ]
        for category in result.categories {
            lines.append("- \(category.name): \(category.fileCount) files, \(category.sizeBytes) bytes")
        }
        lines.append("")
        lines.append("Missing expected core files:")
        lines.append(contentsOf: result.missingCoreFiles.isEmpty ? ["- none"] : result.missingCoreFiles.map { "- \($0)" })
        lines.append("")
        lines.append("German original version likely: \(result.germanVersionLikely ? "yes (heuristic)" : "no/unknown")")
        lines.append("Language packages:")
        lines.append(contentsOf: result.languagePackages.isEmpty ? ["- none"] : result.languagePackages.map { "- \($0)" })
        lines.append("Optional/heuristic files present:")
        lines.append(contentsOf: result.optionalFilesPresent.isEmpty ? ["- none"] : result.optionalFilesPresent.map { "- \($0)" })
        lines.append("Notes:")
        lines.append(contentsOf: result.notes.isEmpty ? ["- none"] : result.notes.map { "- \($0)" })
        lines.append("")
        lines.append("Warnings:")
        lines.append(contentsOf: result.warnings.isEmpty ? ["- none"] : result.warnings.map { "- \($0)" })
        lines.append("")
        lines.append("Archive diagnostics:")
        for probe in result.headerProbes {
            lines.append("- \(probe.relativePath): \(probe.detail)")
            if let bix = probe.bix {
                lines.append("  archiveName=\(bix.archiveName) declaredEntries=\(bix.declaredEntryCount) parsedEntries=\(bix.parsedEntryCount) directoryBytes=\(bix.directoryBytes) trailingBytes=\(bix.trailingBytes)")
                lines.append("  pairedBig=\(bix.pairedBigPath ?? "none") pairedBigBytes=\(bix.pairedBigSizeBytes.map(String.init) ?? "unknown") outsideBig=\(bix.entriesOutsideBig) duplicateHashes=\(bix.duplicateHashEntries)")
                for entry in bix.firstEntries {
                    lines.append("  entry[\(entry.index)] raw=\(entry.rawWords.map { String(format: "0x%08X", $0) }.joined(separator: ",")) hash=\(entry.hashHex) offsetWords=\(entry.payloadOffsetWords) offsetBytes=\(entry.payloadOffsetBytes) compressed1=\(entry.compressedLength1) compressed2=\(entry.compressedLength2) compressedBytes=\(entry.compressedLengthBytes) unknown=\(entry.unknown) decompressed=\(entry.decompressedLength)")
                }
                for warning in bix.warnings {
                    lines.append("  warning: \(warning)")
                }
                if let error = bix.error {
                    lines.append("  error: \(error)")
                }
            }
        }
        lines.append("")
        lines.append("Files:")
        for file in result.files {
            lines.append("- \(file.relativePath) | \(file.sizeBytes) bytes | \(file.category)")
        }
        if result.truncatedFileList {
            lines.append("- File list truncated in app storage; totals cover the full scan.")
        }
        return lines.joined(separator: "\n")
    }

    var diagnosticReportJSON: String? {
        guard let result else { return nil }
        let encoder = JSONEncoder()
        encoder.outputFormatting = [.prettyPrinted, .sortedKeys]
        guard let data = try? encoder.encode(result) else { return nil }
        return String(data: data, encoding: .utf8)
    }

    private func scan(
        url: URL,
        saveBookmark shouldSaveBookmark: Bool,
        securityScopedURL: URL? = nil
    ) {
        guard !isScanning else { return }
        isScanning = true
        errorMessage = nil
        status = "Scanning \(url.lastPathComponent) read-only…"

        // Start security-scoped access synchronously, before the detached
        // scan is scheduled, so a picker grant (especially the HKShip.exe
        // file grant) can never lapse between selection and scanning. The
        // detached scan starts access again for its own duration; the
        // counts are balanced by matching stops.
        let didStartRootAccess = url.startAccessingSecurityScopedResource()
        let didStartScopedAccess =
            securityScopedURL?.startAccessingSecurityScopedResource() ?? false

        Task {
            let scanOutcome = await Task.detached(priority: .userInitiated) {
                Self.scanFolder(url, securityScopedURL: securityScopedURL)
            }.value

            if didStartScopedAccess {
                securityScopedURL?.stopAccessingSecurityScopedResource()
            }
            if didStartRootAccess {
                url.stopAccessingSecurityScopedResource()
            }
            isScanning = false
            switch scanOutcome {
            case .success(let scanResult):
                result = scanResult
                selectedFolderName = scanResult.folderName
                status = "Scan complete. Files were read in place; nothing was copied or changed."
                if shouldSaveBookmark {
                    saveBookmark(for: url)
                }
            case .failure(let message):
                errorMessage = message
                status = "Scan failed."
            }
        }
    }

    private func saveBookmark(for url: URL) {
        let didStartAccess = url.startAccessingSecurityScopedResource()
        defer {
            if didStartAccess {
                url.stopAccessingSecurityScopedResource()
            }
        }
        do {
            let bookmark = try url.bookmarkData(
                options: [],
                includingResourceValuesForKeys: nil,
                relativeTo: nil)
            UserDefaults.standard.set(bookmark, forKey: bookmarkKey)
        } catch {
            // Import still works for this session if bookmark creation fails.
            errorMessage = "Folder scanned, but its bookmark could not be saved: \(error.localizedDescription)"
        }
    }

    private enum ScanOutcome: Sendable {
        case success(GameDataScanResult)
        case failure(String)
    }

    nonisolated private static func scanFolder(
        _ rootURL: URL,
        securityScopedURL: URL?
    ) -> ScanOutcome {
        // Keep every granted scope open for the whole detached scan. For the
        // HKShip.exe fallback the grant may be attached to the file while the
        // scan root is its parent folder; for a folder selection both URLs
        // are the same and starting access twice is balanced by two stops.
        let didStartRootAccess = rootURL.startAccessingSecurityScopedResource()
        let didStartScopedAccess =
            securityScopedURL?.startAccessingSecurityScopedResource() ?? false
        defer {
            if didStartScopedAccess {
                securityScopedURL?.stopAccessingSecurityScopedResource()
            }
            if didStartRootAccess {
                rootURL.stopAccessingSecurityScopedResource()
            }
        }

        let fileManager = FileManager.default
        var isDirectory: ObjCBool = false
        guard fileManager.fileExists(atPath: rootURL.path, isDirectory: &isDirectory),
              isDirectory.boolValue else {
            return .failure("The selected folder is not accessible. iPadOS may have granted access to one file only; copy or move SleepingDogs into the SD Engine folder in the Files app and tap Scan app folder.")
        }

        let resourceKeys: [URLResourceKey] = [.isRegularFileKey, .fileSizeKey, .nameKey]
        guard let enumerator = fileManager.enumerator(
            at: rootURL,
            includingPropertiesForKeys: resourceKeys,
            options: [.skipsPackageDescendants],
            errorHandler: { _, _ in true }) else {
            return .failure("The selected folder could not be listed. iPadOS may have granted access to one file only; copy or move SleepingDogs into the SD Engine folder in the Files app and tap Scan app folder.")
        }

        let rootPath = rootURL.standardizedFileURL.path
        var allFiles: [GameDataFileItem] = []
        var totalFiles = 0
        var totalSize: Int64 = 0
        var categoryCounts: [String: Int] = [:]
        var categorySizes: [String: Int64] = [:]
        var names = Set<String>()
        var warnings: [String] = []
        let storedFileLimit = 5000

        for case let fileURL as URL in enumerator {
            do {
                let values = try fileURL.resourceValues(forKeys: Set(resourceKeys))
                guard values.isRegularFile == true else { continue }
                let size = Int64(values.fileSize ?? 0)
                let standardizedPath = fileURL.standardizedFileURL.path
                let relativePath: String
                if standardizedPath.hasPrefix(rootPath + "/") {
                    relativePath = String(standardizedPath.dropFirst(rootPath.count + 1))
                } else {
                    relativePath = fileURL.lastPathComponent
                }

                let category = categoryName(for: relativePath)
                totalFiles += 1
                totalSize += size
                categoryCounts[category, default: 0] += 1
                categorySizes[category, default: 0] += size
                names.insert(fileURL.lastPathComponent.lowercased())

                if size == 0 && (category == "BIG archives" || category == "BIX indexes" || category == "Wwise PCK") {
                    warnings.append("Zero-byte core file: \(relativePath)")
                }
                if allFiles.count < storedFileLimit {
                    allFiles.append(GameDataFileItem(
                        relativePath: relativePath,
                        sizeBytes: size,
                        category: category))
                }
            } catch {
                warnings.append("Could not read metadata for \(fileURL.lastPathComponent): \(error.localizedDescription)")
            }
        }

        let sortedFiles = allFiles.sorted {
            $0.relativePath.localizedStandardCompare($1.relativePath) == .orderedAscending
        }
        let largestFiles = Array(allFiles.sorted { $0.sizeBytes > $1.sizeBytes }.prefix(10))
        let categoryOrder = ["EXE/DLL", "BIG archives", "BIX indexes", "Wwise PCK", "Video", "Config/data", "Other"]
        let categories = categoryOrder.compactMap { name -> GameDataCategoryItem? in
            guard let count = categoryCounts[name], count > 0 else { return nil }
            return GameDataCategoryItem(
                name: name,
                fileCount: count,
                sizeBytes: categorySizes[name, default: 0])
        }

        // AnimationNIS and HD texture archives also exist in the 2012
        // original, so they are not Definitive Edition markers.
        let definitiveMarkers = names.contains("sdhdship.exe") || names.contains("gamehd2.big")
        let originalMarkers = names.contains("hkship.exe") || names.contains("seekfreeboot.big")
        let edition: String
        if definitiveMarkers && originalMarkers {
            edition = "Mixed or incomplete"
            warnings.append("Markers for both the 2012 and Definitive editions were found.")
        } else if definitiveMarkers {
            edition = "Sleeping Dogs: Definitive Edition"
        } else if originalMarkers {
            edition = "Sleeping Dogs (2012)"
        } else {
            edition = "Unknown"
            warnings.append("No known Sleeping Dogs PC executable was found.")
        }

        var required = [
            "game.big", "game.bix", "global.big", "global.bix",
            "characters.big", "characters.bix", "animation.big", "animation.bix",
            "ui.big", "ui.bix", "vehicles.big", "vehicles.bix", "sfx.pck",
        ]
        var notes: [String] = []
        if definitiveMarkers && !originalMarkers {
            required += [
                "sdhdship.exe", "gamehd.big", "gamehd.bix", "gamehd2.big", "gamehd2.bix",
                "charactershd.big", "charactershd.bix", "animationnis.big", "animationnis.bix",
                "prefabdata.big", "prefabdata.bix",
            ]
        } else if originalMarkers && !definitiveMarkers {
            required += ["hkship.exe", "animationnis.big", "animationnis.bix"]
            if !names.contains("seekfreeboot.big") || !names.contains("seekfreeboot.bix") {
                warnings.append("SeekFreeBoot.big/.bix not both found; this original-archive pair is heuristic/optional until verified against the German Steam install.")
            }
            notes.append("Definitive-only archives such as GameHD2 are not expected for the 2012 original.")
            notes.append("GameHD/CharactersHD, if present, are treated as optional High Resolution Texture Pack archives for the original, not Definitive Edition markers.")
            notes.append("PrefabData is not required for the 2012 original; its presence is recorded as optional/heuristic only.")
        } else if !names.contains("sdhdship.exe") && !names.contains("hkship.exe") {
            required.append("sdhdship.exe or hkship.exe")
        }

        var missing = required.filter { !names.contains($0) }
        let languagePackages = allFiles
            .filter {
                $0.relativePath.lowercased().hasSuffix(".pck") &&
                !$0.relativePath.lowercased().hasSuffix("sfx.pck")
            }
            .map(\.relativePath)
            .sorted()
        if languagePackages.isEmpty {
            if originalMarkers && !definitiveMarkers {
                missing.append("language .pck under Data/Audio/HK (exact German package name to verify)")
            } else if definitiveMarkers && !originalMarkers {
                missing.append("language .pck under data/Audio/SD2 (for example English(US).pck)")
            } else {
                missing.append("language .pck (exact name depends on edition/language)")
            }
        }
        let hasGermanMarker = allFiles.contains { file in
            let path = file.relativePath.lowercased()
            return path.contains("german") || path.contains("deutsch") ||
                path.contains("de-de") || path.contains("_de.") || path.contains("/de/")
        }
        let germanVersionLikely = originalMarkers && !definitiveMarkers && hasGermanMarker
        if germanVersionLikely {
            notes.append("German original-version marker found in a file/path name; exact language package naming still needs diagnostic-report verification.")
        }
        let optionalFilesPresent = [
            "seekfreeboot.big", "seekfreeboot.bix", "gamehd.big", "gamehd.bix",
            "charactershd.big", "charactershd.bix", "prefabdata.big", "prefabdata.bix",
        ].filter { names.contains($0) }.sorted()

        for name in names.sorted() {
            if name.hasSuffix(".big") {
                let indexName = String(name.dropLast(4)) + ".bix"
                if !names.contains(indexName) {
                    warnings.append("BIG without paired BIX: \(name)")
                }
            } else if name.hasSuffix(".bix") {
                let archiveName = String(name.dropLast(4)) + ".big"
                if !names.contains(archiveName) {
                    warnings.append("BIX without paired BIG: \(name)")
                }
            }
        }

        let probes = headerProbes(rootURL: rootURL, files: sortedFiles)
        return .success(GameDataScanResult(
            folderName: rootURL.lastPathComponent,
            edition: edition,
            totalFiles: totalFiles,
            totalSizeBytes: totalSize,
            categories: categories,
            largestFiles: largestFiles,
            missingCoreFiles: Array(Set(missing)).sorted(),
            warnings: Array(Set(warnings)).sorted(),
            languagePackages: languagePackages,
            optionalFilesPresent: optionalFilesPresent,
            notes: Array(Set(notes)).sorted(),
            germanVersionLikely: germanVersionLikely,
            headerProbes: probes,
            files: sortedFiles,
            truncatedFileList: totalFiles > storedFileLimit))
    }

    nonisolated private static func categoryName(for relativePath: String) -> String {
        let code = relativePath.withCString { sdieGameDataCategory($0) }
        switch code {
        case 0: return "EXE/DLL"
        case 1: return "BIG archives"
        case 2: return "BIX indexes"
        case 3: return "Wwise PCK"
        case 4: return "Video"
        case 5: return "Config/data"
        default: return "Other"
        }
    }

    nonisolated private static func headerProbes(
        rootURL: URL,
        files: [GameDataFileItem]) -> [GameDataHeaderProbe]
    {
        var bigByStem: [String: GameDataFileItem] = [:]
        for file in files where file.category == "BIG archives" {
            let name = (file.relativePath as NSString).lastPathComponent.lowercased()
            bigByStem[String(name.dropLast(4))] = file
        }

        let archiveFiles = files.filter {
            $0.category == "BIG archives" || $0.category == "BIX indexes"
        }.prefix(32)

        return archiveFiles.map { file in
            let url = rootURL.appendingPathComponent(file.relativePath)
            do {
                let handle = try FileHandle(forReadingFrom: url)
                defer { try? handle.close() }

                if file.category == "BIX indexes" {
                    let name = (file.relativePath as NSString).lastPathComponent.lowercased()
                    let pairedBig = bigByStem[String(name.dropLast(4))]
                    return try parseBix(
                        file: file,
                        pairedBig: pairedBig,
                        handle: handle)
                }

                let sample = try handle.read(upToCount: 16) ?? Data()
                let hex = sample.map { String(format: "%02X", $0) }.joined(separator: " ")
                return GameDataHeaderProbe(
                    relativePath: file.relativePath,
                    detail: "BIG payload; first bytes: \(hex.isEmpty ? "none" : hex). Directory is in the paired BIX.",
                    isValid: nil,
                    bix: nil)
            } catch {
                return GameDataHeaderProbe(
                    relativePath: file.relativePath,
                    detail: "Archive metadata could not be read: \(error.localizedDescription)",
                    isValid: false,
                    bix: nil)
            }
        }
    }

    nonisolated private static func parseBix(
        file: GameDataFileItem,
        pairedBig: GameDataFileItem?,
        handle: FileHandle) throws -> GameDataHeaderProbe
    {
        let header = try handle.read(upToCount: 192) ?? Data()
        func failure(_ message: String, diagnostic: BixDiagnostic? = nil) -> GameDataHeaderProbe {
            GameDataHeaderProbe(
                relativePath: file.relativePath,
                detail: message,
                isValid: false,
                bix: diagnostic)
        }

        guard header.count >= 192 else {
            return failure("BIX sample is smaller than the documented 192-byte header.")
        }
        let headerBytes = [UInt8](header)
        guard Array(headerBytes[0..<4]) == [168, 64, 92, 44] else {
            return failure("BIX magic does not match the publicly documented value.")
        }

        func read32(_ bytes: [UInt8], _ offset: Int) -> UInt32 {
            UInt32(bytes[offset]) |
                (UInt32(bytes[offset + 1]) << 8) |
                (UInt32(bytes[offset + 2]) << 16) |
                (UInt32(bytes[offset + 3]) << 24)
        }

        let declaredLengthPlus16 = read32(headerBytes, 4)
        let repeatedLength = read32(headerBytes, 8)
        let entryCount = read32(headerBytes, 112)
        let directoryBytes = UInt64(entryCount) * 24
        let minimumSize = Int64(192) + Int64(clamping: directoryBytes)
        let archiveNameBytes = headerBytes[68..<104].prefix { $0 != 0 }
        let archiveName = String(bytes: Array(archiveNameBytes), encoding: .ascii) ?? ""

        func diagnostic(
            parsedEntryCount: Int = 0,
            firstEntries: [BixEntryDiagnostic] = [],
            entriesOutsideBig: Int = 0,
            duplicateHashEntries: Int = 0,
            zeroCompressed: Int = 0,
            zeroDecompressed: Int = 0,
            warnings: [String] = [],
            error: String? = nil) -> BixDiagnostic
        {
            BixDiagnostic(
                archiveName: archiveName,
                declaredEntryCount: entryCount,
                parsedEntryCount: parsedEntryCount,
                storedEntryCount: firstEntries.count,
                directoryBytes: directoryBytes,
                trailingBytes: file.sizeBytes - minimumSize,
                pairedBigPath: pairedBig?.relativePath,
                pairedBigSizeBytes: pairedBig?.sizeBytes,
                entriesOutsideBig: entriesOutsideBig,
                duplicateHashEntries: duplicateHashEntries,
                zeroCompressedLengthEntries: zeroCompressed,
                zeroDecompressedLengthEntries: zeroDecompressed,
                firstEntries: firstEntries,
                warnings: warnings,
                error: error)
        }

        if declaredLengthPlus16 != repeatedLength {
            let message = "BIX length fields differ."
            return failure(message, diagnostic: diagnostic(error: message))
        }
        if declaredLengthPlus16 < 16 || Int64(declaredLengthPlus16 - 16) != file.sizeBytes {
            let message = "Declared BIX length does not match the actual file size."
            return failure(message, diagnostic: diagnostic(error: message))
        }
        if file.sizeBytes < minimumSize {
            let message = "BIX is too small for \(entryCount) declared entries."
            return failure(message, diagnostic: diagnostic(error: message))
        }

        // BIX indexes are small compared with BIG payloads, but cap the sample
        // anyway so a malformed header cannot trigger a huge allocation.
        let maximumDirectorySample = 1_048_576
        let bytesToRead = Int(min(directoryBytes, UInt64(maximumDirectorySample)))
        let directoryData = bytesToRead > 0
            ? (try handle.read(upToCount: bytesToRead) ?? Data())
            : Data()
        let directoryBytesRead = [UInt8](directoryData)
        let parsedEntryCount = min(Int(entryCount), directoryBytesRead.count / 24)

        var warnings: [String] = []
        if parsedEntryCount < Int(entryCount) {
            warnings.append("Only a prefix of the BIX directory was read for diagnostics.")
        }
        if file.sizeBytes > minimumSize {
            warnings.append("Trailing bytes after the documented directory; meaning unknown.")
        }
        if pairedBig == nil {
            warnings.append("No paired BIG file was found, so payload ranges could not be checked.")
        }

        var firstEntries: [BixEntryDiagnostic] = []
        var seenHashes = Set<UInt32>()
        var entriesOutsideBig = 0
        var duplicateHashEntries = 0
        var zeroCompressed = 0
        var zeroDecompressed = 0

        for index in 0..<parsedEntryCount {
            let offset = index * 24
            let rawWords = (0..<6).map { read32(directoryBytesRead, offset + $0 * 4) }
            let payloadOffsetBytes = UInt64(rawWords[1]) * 4
            let compressedLengthBytes = UInt64(rawWords[2]) + UInt64(rawWords[3])
            let withinBig: Bool?
            if let pairedBig {
                let bigSize = UInt64(max(pairedBig.sizeBytes, 0))
                let isWithin = payloadOffsetBytes <= bigSize &&
                    compressedLengthBytes <= bigSize - payloadOffsetBytes
                withinBig = isWithin
                if !isWithin {
                    entriesOutsideBig += 1
                }
            } else {
                withinBig = nil
            }
            if compressedLengthBytes == 0 {
                zeroCompressed += 1
            }
            if rawWords[5] == 0 {
                zeroDecompressed += 1
            }
            if !seenHashes.insert(rawWords[0]).inserted {
                duplicateHashEntries += 1
            }
            if firstEntries.count < 8 {
                firstEntries.append(BixEntryDiagnostic(
                    index: index,
                    rawWords: rawWords,
                    hashHex: String(format: "0x%08X", rawWords[0]),
                    payloadOffsetWords: rawWords[1],
                    payloadOffsetBytes: payloadOffsetBytes,
                    compressedLength1: rawWords[2],
                    compressedLength2: rawWords[3],
                    compressedLengthBytes: compressedLengthBytes,
                    unknown: rawWords[4],
                    decompressedLength: rawWords[5],
                    payloadRangeWithinBig: withinBig))
            }
        }

        if entriesOutsideBig > 0 {
            warnings.append("Some derived payload ranges fall outside the paired BIG; offset/length interpretation needs verification on real files.")
        }
        if duplicateHashEntries > 0 {
            warnings.append("Duplicate BIX hash values were found.")
        }

        let resultDiagnostic = diagnostic(
            parsedEntryCount: parsedEntryCount,
            firstEntries: firstEntries,
            entriesOutsideBig: entriesOutsideBig,
            duplicateHashEntries: duplicateHashEntries,
            zeroCompressed: zeroCompressed,
            zeroDecompressed: zeroDecompressed,
            warnings: warnings)
        return GameDataHeaderProbe(
            relativePath: file.relativePath,
            detail: "Valid BIX directory · \(entryCount) declared · \(parsedEntryCount) parsed" +
                (archiveName.isEmpty ? "" : " · archive name: \(archiveName)"),
            isValid: true,
            bix: resultDiagnostic)
    }
}

/// Document picker subclass that attaches the presentation delegate at the
/// point UIKit has actually created the sheet's presentation controller, so
/// swipe-to-dismiss is reported even if `presentationController` was still
/// nil when the picker was configured.
final class GameDataDocumentPickerViewController: UIDocumentPickerViewController {
    override func viewWillAppear(_ animated: Bool) {
        super.viewWillAppear(animated)
        presentationController?.delegate =
            delegate as? UIAdaptivePresentationControllerDelegate
    }
}

/// Delegate for the imperatively presented document picker.
///
/// `UIDocumentPickerViewController.delegate` is weak, so
/// `GameDataImportModel` retains this object (and the picker) until exactly
/// one terminal callback has been delivered. The class is intentionally not
/// `@MainActor`-isolated: the delegate protocols are nonisolated, UIKit calls
/// them on the main thread, and the completion hops explicitly to the main
/// actor before touching model state.
final class GameDataDocumentPickerDelegate: NSObject,
    UIDocumentPickerDelegate,
    UIAdaptivePresentationControllerDelegate
{
    private let onResult: @MainActor (Result<[URL], Error>) -> Void
    private var didFinish = false

    init(onResult: @escaping @MainActor (Result<[URL], Error>) -> Void) {
        self.onResult = onResult
        super.init()
    }

    func documentPicker(
        _ controller: UIDocumentPickerViewController,
        didPickDocumentsAt urls: [URL]
    ) {
        finish(with: .success(urls))
    }

    func documentPickerWasCancelled(
        _ controller: UIDocumentPickerViewController
    ) {
        finish(with: .failure(Self.cancellationError))
    }

    func presentationControllerDidDismiss(
        _ presentationController: UIPresentationController
    ) {
        // Covers swipe-to-dismiss, which does not always go through
        // `documentPickerWasCancelled`. The `didFinish` guard prevents this
        // from overwriting a real selection.
        finish(with: .failure(Self.cancellationError))
    }

    private func finish(with result: Result<[URL], Error>) {
        guard !didFinish else { return }
        didFinish = true

        let onResult = self.onResult
        DispatchQueue.main.async {
            MainActor.assumeIsolated {
                onResult(result)
            }
        }
    }

    private static var cancellationError: NSError {
        NSError(
            domain: NSCocoaErrorDomain,
            code: NSUserCancelledError,
            userInfo: [NSLocalizedDescriptionKey: "Selection cancelled."])
    }
}

struct GameDataImportPanel: View {
    @ObservedObject var model: GameDataImportModel
    @Binding var isVisible: Bool

    var body: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                VStack(alignment: .leading, spacing: 2) {
                    Text("Sleeping Dogs game data")
                        .font(.headline)
                    Text("Read-only import and validation")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }
                Spacer()
                Button {
                    isVisible = false
                } label: {
                    Image(systemName: "xmark.circle.fill")
                        .font(.title3)
                }
                .accessibilityLabel("Close game data panel")
            }

            // Three independent import routes, so one broken picker path
            // cannot block the diagnostic scan:
            // 1. folder picker, 2. HKShip.exe file picker, 3. app folder.
            VStack(alignment: .leading, spacing: 10) {
                HStack(spacing: 10) {
                    Button {
                        model.presentFolderPicker()
                    } label: {
                        Label("Select PC folder", systemImage: "folder.badge.plus")
                    }
                    .buttonStyle(.borderedProminent)
                    .disabled(model.isImporterPresented || model.isScanning)

                    Button {
                        model.presentExecutablePicker()
                    } label: {
                        Label("Select HKShip.exe", systemImage: "doc.badge.plus")
                    }
                    .buttonStyle(.bordered)
                    .disabled(model.isImporterPresented || model.isScanning)
                }

                HStack(spacing: 10) {
                    Button {
                        model.scanAppFolder()
                    } label: {
                        Label("Scan app folder", systemImage: "internaldrive")
                    }
                    .buttonStyle(.bordered)
                    .disabled(model.isImporterPresented || model.isScanning)

                    Button {
                        model.rescan()
                    } label: {
                        Label("Rescan", systemImage: "arrow.clockwise")
                    }
                    .buttonStyle(.bordered)
                    .disabled(model.isImporterPresented || model.isScanning)
                }

                if model.diagnosticReportText != nil || model.diagnosticReportJSON != nil {
                    HStack(spacing: 10) {
                        if let report = model.diagnosticReportText {
                            ShareLink(item: report) {
                                Label("Share report", systemImage: "square.and.arrow.up")
                            }
                            .buttonStyle(.bordered)
                        }
                        if let report = model.diagnosticReportJSON {
                            ShareLink(item: report) {
                                Label("Share JSON", systemImage: "curlybraces")
                            }
                            .buttonStyle(.bordered)
                        }
                    }
                }
            }

            if model.isScanning {
                HStack(spacing: 8) {
                    ProgressView()
                    Text(model.status)
                }
                .font(.callout)
            } else {
                Text(model.status)
                    .font(.callout)
            }

            if let errorMessage = model.errorMessage {
                Text(errorMessage)
                    .font(.callout)
                    .foregroundStyle(.red)
            }

            if let result = model.result {
                ScrollView {
                    VStack(alignment: .leading, spacing: 14) {
                        summarySection(result)
                        categorySection(result)
                        missingSection(result)
                        warningSection(result)
                        largestSection(result)
                        probeSection(result)
                        fileListSection(result)
                    }
                    .frame(maxWidth: .infinity, alignment: .leading)
                }
            } else {
                Text("Three ways to import:\n1. Select PC folder: choose the SleepingDogs folder itself, then tap Open.\n2. Select HKShip.exe: choose HKShip.exe inside SleepingDogs; its folder is scanned.\n3. Scan app folder: in the Files app, copy or move SleepingDogs into the SD Engine folder, then tap Scan app folder.\nThe scan is read-only and does not modify the game files.")
                    .font(.callout)
                    .foregroundStyle(.secondary)
                Spacer(minLength: 0)
            }
        }
        .padding(16)
        .frame(width: 470)
        .frame(maxHeight: .infinity)
        .background(.regularMaterial, in: RoundedRectangle(cornerRadius: 18))
        .shadow(radius: 18)
        .padding(16)
    }

    private func summarySection(_ result: GameDataScanResult) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            sectionTitle("Summary")
            Text("Folder: \(result.folderName)")
            Text("Detected edition: \(result.edition)")
            Text("Files: \(result.totalFiles) · Total: \(formatBytes(result.totalSizeBytes))")
            if result.germanVersionLikely {
                Text("German original version likely (heuristic marker found).")
                    .foregroundStyle(.secondary)
            }
            if !result.languagePackages.isEmpty {
                Text("Language packages: \(result.languagePackages.joined(separator: ", "))")
                    .foregroundStyle(.secondary)
            }
            if !result.optionalFilesPresent.isEmpty {
                Text("Optional/heuristic files: \(result.optionalFilesPresent.joined(separator: ", "))")
                    .foregroundStyle(.secondary)
            }
            ForEach(result.notes, id: \.self) { note in
                Text(note)
                    .foregroundStyle(.secondary)
            }
            if result.truncatedFileList {
                Text("File list is truncated to the first 5,000 stored entries; totals still cover the full scan.")
                    .foregroundStyle(.orange)
            }
        }
        .font(.callout)
    }

    private func categorySection(_ result: GameDataScanResult) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            sectionTitle("Categories")
            ForEach(result.categories) { category in
                HStack {
                    Text(category.name)
                    Spacer()
                    Text("\(category.fileCount) · \(formatBytes(category.sizeBytes))")
                        .monospacedDigit()
                }
            }
        }
        .font(.callout)
    }

    private func missingSection(_ result: GameDataScanResult) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            sectionTitle("Missing expected core files")
            if result.missingCoreFiles.isEmpty {
                Label("No expected core files are missing.", systemImage: "checkmark.circle.fill")
                    .foregroundStyle(.green)
            } else {
                ForEach(result.missingCoreFiles, id: \.self) { name in
                    Label(name, systemImage: "exclamationmark.triangle.fill")
                        .foregroundStyle(.orange)
                }
            }
        }
        .font(.callout)
    }

    private func warningSection(_ result: GameDataScanResult) -> some View {
        Group {
            if !result.warnings.isEmpty {
                VStack(alignment: .leading, spacing: 4) {
                    sectionTitle("Warnings")
                    ForEach(result.warnings, id: \.self) { warning in
                        Text("• \(warning)")
                            .foregroundStyle(.orange)
                    }
                }
                .font(.callout)
            }
        }
    }

    private func largestSection(_ result: GameDataScanResult) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            sectionTitle("Largest files")
            ForEach(result.largestFiles) { file in
                HStack(alignment: .firstTextBaseline) {
                    Text(file.relativePath)
                        .lineLimit(2)
                    Spacer()
                    Text(formatBytes(file.sizeBytes))
                        .monospacedDigit()
                }
            }
        }
        .font(.callout)
    }

    private func probeSection(_ result: GameDataScanResult) -> some View {
        VStack(alignment: .leading, spacing: 6) {
            sectionTitle("Archive header probes")
            ForEach(result.headerProbes) { probe in
                VStack(alignment: .leading, spacing: 2) {
                    HStack(spacing: 6) {
                        Image(systemName: probeIcon(probe.isValid))
                            .foregroundStyle(probeColor(probe.isValid))
                        Text(probe.relativePath)
                            .fontWeight(.semibold)
                    }
                    Text(probe.detail)
                        .foregroundStyle(.secondary)
                    if let bix = probe.bix {
                        Text("Parsed \(bix.parsedEntryCount)/\(bix.declaredEntryCount) entries · directory \(formatBytes(Int64(clamping: bix.directoryBytes))) · trailing \(bix.trailingBytes) bytes")
                            .foregroundStyle(.secondary)
                        Text("Paired BIG: \(bix.pairedBigPath ?? "none") · outside BIG: \(bix.entriesOutsideBig) · duplicate hashes: \(bix.duplicateHashEntries)")
                            .foregroundStyle(.secondary)
                        ForEach(bix.firstEntries) { entry in
                            Text("#\(entry.index) hash \(entry.hashHex) · offset \(entry.payloadOffsetBytes) · compressed \(entry.compressedLength1)+\(entry.compressedLength2)=\(entry.compressedLengthBytes) · unknown \(entry.unknown) · decompressed \(entry.decompressedLength)")
                                .font(.caption.monospaced())
                                .textSelection(.enabled)
                            Text("raw: \(entry.rawWords.map { String(format: "0x%08X", $0) }.joined(separator: " "))")
                                .font(.caption2.monospaced())
                                .foregroundStyle(.secondary)
                                .textSelection(.enabled)
                        }
                        ForEach(bix.warnings, id: \.self) { warning in
                            Text("Warning: \(warning)")
                                .foregroundStyle(.orange)
                        }
                        if let error = bix.error {
                            Text("Error: \(error)")
                                .foregroundStyle(.red)
                        }
                    }
                }
            }
        }
        .font(.callout)
    }

    private func fileListSection(_ result: GameDataScanResult) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            sectionTitle("Files")
            ForEach(result.files) { file in
                HStack(alignment: .firstTextBaseline) {
                    VStack(alignment: .leading, spacing: 1) {
                        Text(file.relativePath)
                            .lineLimit(2)
                        Text(file.category)
                            .font(.caption)
                            .foregroundStyle(.secondary)
                    }
                    Spacer()
                    Text(formatBytes(file.sizeBytes))
                        .monospacedDigit()
                }
            }
        }
        .font(.callout)
    }

    private func sectionTitle(_ title: String) -> some View {
        Text(title)
            .font(.subheadline.weight(.semibold))
    }

    private func probeIcon(_ isValid: Bool?) -> String {
        switch isValid {
        case .some(true): return "checkmark.circle.fill"
        case .some(false): return "xmark.circle.fill"
        case .none: return "info.circle.fill"
        }
    }

    private func probeColor(_ isValid: Bool?) -> Color {
        switch isValid {
        case .some(true): return .green
        case .some(false): return .red
        case .none: return .blue
        }
    }

    private func formatBytes(_ bytes: Int64) -> String {
        ByteCountFormatter.string(fromByteCount: bytes, countStyle: .file)
    }
}

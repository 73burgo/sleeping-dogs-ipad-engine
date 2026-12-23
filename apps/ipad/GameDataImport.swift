import Foundation
import SwiftUI
import UniformTypeIdentifiers

@_silgen_name("sdie_game_data_category")
private func sdieGameDataCategory(_ relativePath: UnsafePointer<CChar>) -> Int32

struct GameDataFileItem: Identifiable, Sendable {
    var id: String { relativePath }
    let relativePath: String
    let sizeBytes: Int64
    let category: String
}

struct GameDataCategoryItem: Identifiable, Sendable {
    var id: String { name }
    let name: String
    let fileCount: Int
    let sizeBytes: Int64
}

struct GameDataHeaderProbe: Identifiable, Sendable {
    var id: String { relativePath }
    let relativePath: String
    let detail: String
    let isValid: Bool?
}

struct GameDataScanResult: Sendable {
    let folderName: String
    let edition: String
    let totalFiles: Int
    let totalSizeBytes: Int64
    let categories: [GameDataCategoryItem]
    let largestFiles: [GameDataFileItem]
    let missingCoreFiles: [String]
    let warnings: [String]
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
    private var didRestoreBookmark = false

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

    func handleImporterResult(_ importResult: Result<[URL], Error>) {
        switch importResult {
        case .success(let urls):
            guard let url = urls.first else {
                errorMessage = "No folder was selected."
                return
            }
            selectedFolderURL = url
            selectedFolderName = url.lastPathComponent
            scan(url: url, saveBookmark: true)
        case .failure(let error):
            // User cancellation is also reported as a failure by SwiftUI.
            let cocoaError = error as NSError
            if cocoaError.domain == NSCocoaErrorDomain && cocoaError.code == NSUserCancelledError {
                status = "Folder selection cancelled."
            } else {
                errorMessage = "Folder selection failed: \(error.localizedDescription)"
            }
        }
    }

    func rescan() {
        guard let selectedFolderURL else {
            isImporterPresented = true
            return
        }
        scan(url: selectedFolderURL, saveBookmark: false)
    }

    private func scan(url: URL, saveBookmark: Bool) {
        guard !isScanning else { return }
        isScanning = true
        errorMessage = nil
        status = "Scanning \(url.lastPathComponent) read-only…"

        Task {
            let scanOutcome = await Task.detached(priority: .userInitiated) {
                Self.scanFolder(url)
            }.value

            isScanning = false
            switch scanOutcome {
            case .success(let scanResult):
                result = scanResult
                selectedFolderName = scanResult.folderName
                status = "Scan complete. Files were read in place; nothing was copied or changed."
                if saveBookmark {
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

    nonisolated private static func scanFolder(_ rootURL: URL) -> ScanOutcome {
        let didStartAccess = rootURL.startAccessingSecurityScopedResource()
        defer {
            if didStartAccess {
                rootURL.stopAccessingSecurityScopedResource()
            }
        }

        let fileManager = FileManager.default
        var isDirectory: ObjCBool = false
        guard fileManager.fileExists(atPath: rootURL.path, isDirectory: &isDirectory),
              isDirectory.boolValue else {
            return .failure("The selected item is not an accessible folder.")
        }

        let resourceKeys: [URLResourceKey] = [.isRegularFileKey, .fileSizeKey, .nameKey]
        guard let enumerator = fileManager.enumerator(
            at: rootURL,
            includingPropertiesForKeys: resourceKeys,
            options: [.skipsPackageDescendants],
            errorHandler: { _, _ in true }) else {
            return .failure("The selected folder could not be enumerated.")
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

        let definitiveMarkers = names.contains("sdhdship.exe") || names.contains("gamehd2.big") || names.contains("animationnis.big")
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
        if definitiveMarkers && !originalMarkers {
            required += [
                "sdhdship.exe", "gamehd.big", "gamehd.bix", "gamehd2.big", "gamehd2.bix",
                "charactershd.big", "charactershd.bix", "animationnis.big", "animationnis.bix",
            ]
        } else if originalMarkers && !definitiveMarkers {
            required.append("hkship.exe")
        } else if !names.contains("sdhdship.exe") && !names.contains("hkship.exe") {
            required.append("sdhdship.exe or hkship.exe")
        }

        var missing = required.filter { !names.contains($0) }
        let hasLanguagePackage = allFiles.contains {
            $0.relativePath.lowercased().hasSuffix(".pck") &&
            !$0.relativePath.lowercased().hasSuffix("sfx.pck")
        }
        if !hasLanguagePackage {
            missing.append("language .pck (for example English(US).pck)")
        }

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
        let archiveFiles = files.filter {
            $0.category == "BIG archives" || $0.category == "BIX indexes"
        }.prefix(24)

        return archiveFiles.map { file in
            let url = rootURL.appendingPathComponent(file.relativePath)
            do {
                let handle = try FileHandle(forReadingFrom: url)
                defer { try? handle.close() }
                let sample = try handle.read(upToCount: 192) ?? Data()

                if file.category == "BIX indexes" {
                    return validateBix(file: file, sample: sample)
                }
                let hex = sample.prefix(16).map { String(format: "%02X", $0) }.joined(separator: " ")
                return GameDataHeaderProbe(
                    relativePath: file.relativePath,
                    detail: "BIG payload; first bytes: \(hex.isEmpty ? "none" : hex). Directory is in the paired BIX.",
                    isValid: nil)
            } catch {
                return GameDataHeaderProbe(
                    relativePath: file.relativePath,
                    detail: "Header could not be read: \(error.localizedDescription)",
                    isValid: false)
            }
        }
    }

    nonisolated private static func validateBix(
        file: GameDataFileItem,
        sample: Data) -> GameDataHeaderProbe
    {
        guard sample.count >= 192 else {
            return GameDataHeaderProbe(
                relativePath: file.relativePath,
                detail: "BIX sample is smaller than the documented 192-byte header.",
                isValid: false)
        }
        let bytes = [UInt8](sample)
        guard Array(bytes[0..<4]) == [168, 64, 92, 44] else {
            return GameDataHeaderProbe(
                relativePath: file.relativePath,
                detail: "BIX magic does not match the publicly documented value.",
                isValid: false)
        }

        func read32(_ offset: Int) -> UInt32 {
            UInt32(bytes[offset]) |
                (UInt32(bytes[offset + 1]) << 8) |
                (UInt32(bytes[offset + 2]) << 16) |
                (UInt32(bytes[offset + 3]) << 24)
        }

        let declaredLengthPlus16 = read32(4)
        let repeatedLength = read32(8)
        let entryCount = read32(112)
        let minimumSize = Int64(192) + Int64(entryCount) * 24
        let archiveNameBytes = bytes[68..<104].prefix { $0 != 0 }
        let archiveName = String(bytes: Array(archiveNameBytes), encoding: .ascii) ?? ""

        if declaredLengthPlus16 != repeatedLength {
            return GameDataHeaderProbe(
                relativePath: file.relativePath,
                detail: "BIX length fields differ.",
                isValid: false)
        }
        if declaredLengthPlus16 < 16 || Int64(declaredLengthPlus16 - 16) != file.sizeBytes {
            return GameDataHeaderProbe(
                relativePath: file.relativePath,
                detail: "Declared BIX length does not match the actual file size.",
                isValid: false)
        }
        if file.sizeBytes < minimumSize {
            return GameDataHeaderProbe(
                relativePath: file.relativePath,
                detail: "BIX is too small for \(entryCount) declared entries.",
                isValid: false)
        }
        return GameDataHeaderProbe(
            relativePath: file.relativePath,
            detail: "Valid documented BIX header · \(entryCount) entries" +
                (archiveName.isEmpty ? "" : " · archive name: \(archiveName)"),
            isValid: true)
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

            HStack(spacing: 10) {
                Button {
                    model.isImporterPresented = true
                } label: {
                    Label("Select PC folder", systemImage: "folder.badge.plus")
                }
                .buttonStyle(.borderedProminent)

                Button {
                    model.rescan()
                } label: {
                    Label("Rescan", systemImage: "arrow.clockwise")
                }
                .buttonStyle(.bordered)
                .disabled(model.isScanning)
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
                Text("Select the folder containing sdhdship.exe or HKShip.exe. The app will not copy, move or modify the game files.")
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

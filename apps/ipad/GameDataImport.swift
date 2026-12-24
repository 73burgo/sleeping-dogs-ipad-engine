import Foundation
import SwiftUI
import UIKit
import UniformTypeIdentifiers

@_silgen_name("sdie_game_data_category")
private func sdieGameDataCategory(_ relativePath: UnsafePointer<CChar>) -> Int32

@_silgen_name("sdie_qcmp_has_magic")
private func sdieQcmpHasMagic(_ input: UnsafePointer<UInt8>?, _ inputSize: Int) -> Int32

@_silgen_name("sdie_qcmp_decompress")
private func sdieQcmpDecompress(
    _ input: UnsafePointer<UInt8>?,
    _ inputSize: Int,
    _ output: UnsafeMutablePointer<UInt8>?,
    _ outputCapacity: Int,
    _ outputSize: UnsafeMutablePointer<Int>?,
    _ uncompressedHash: UnsafeMutablePointer<UInt64>?,
    _ headerCompressedSize: UnsafeMutablePointer<Int64>?,
    _ headerUncompressedSize: UnsafeMutablePointer<Int64>?,
    _ isBigEndian: UnsafeMutablePointer<Int32>?,
    _ consumedInputBytes: UnsafeMutablePointer<Int>?,
    _ errorBuffer: UnsafeMutablePointer<CChar>?,
    _ errorBufferCapacity: Int) -> Int32

@_silgen_name("sdie_qcmp_decompress_raw")
private func sdieQcmpDecompressRaw(
    _ input: UnsafePointer<UInt8>?,
    _ inputSize: Int,
    _ output: UnsafeMutablePointer<UInt8>?,
    _ outputSize: Int,
    _ consumedInputBytes: UnsafeMutablePointer<Int>?,
    _ errorBuffer: UnsafeMutablePointer<CChar>?,
    _ errorBufferCapacity: Int) -> Int32

@_silgen_name("sdie_classify_resource")
private func sdieClassifyResource(
    _ data: UnsafePointer<UInt8>?,
    _ dataSize: Int,
    _ ddsWidth: UnsafeMutablePointer<UInt32>?,
    _ ddsHeight: UnsafeMutablePointer<UInt32>?,
    _ ddsMipMapCount: UnsafeMutablePointer<UInt32>?,
    _ fourCcBuffer: UnsafeMutablePointer<CChar>?,
    _ fourCcBufferCapacity: Int,
    _ dxgiFormat: UnsafeMutablePointer<Int64>?) -> Int32

@_silgen_name("sdie_decode_dds")
private func sdieDecodeDds(
    _ data: UnsafePointer<UInt8>?,
    _ dataSize: Int,
    _ output: UnsafeMutablePointer<UInt8>?,
    _ outputCapacity: Int,
    _ outputSize: UnsafeMutablePointer<Int>?,
    _ width: UnsafeMutablePointer<UInt32>?,
    _ height: UnsafeMutablePointer<UInt32>?,
    _ isBc7: UnsafeMutablePointer<Int32>?,
    _ formatBuffer: UnsafeMutablePointer<CChar>?,
    _ formatCapacity: Int,
    _ errorBuffer: UnsafeMutablePointer<CChar>?,
    _ errorCapacity: Int) -> Int32

@_silgen_name("sdie_resource_kind_name")
private func sdieResourceKindName(_ kind: Int32) -> UnsafePointer<CChar>?

@_silgen_name("sdie_find_embedded_image")
private func sdieFindEmbeddedImage(
    _ data: UnsafePointer<UInt8>?,
    _ dataSize: Int,
    _ offset: UnsafeMutablePointer<Int>?,
    _ ddsWidth: UnsafeMutablePointer<UInt32>?,
    _ ddsHeight: UnsafeMutablePointer<UInt32>?,
    _ ddsMipMapCount: UnsafeMutablePointer<UInt32>?,
    _ fourCcBuffer: UnsafeMutablePointer<CChar>?,
    _ fourCcBufferCapacity: Int,
    _ dxgiFormat: UnsafeMutablePointer<Int64>?) -> Int32

@_silgen_name("sdie_analyze_chunks")
private func sdieAnalyzeChunks(
    _ data: UnsafePointer<UInt8>?,
    _ dataSize: Int,
    _ summaryBuffer: UnsafeMutablePointer<CChar>?,
    _ summaryCapacity: Int,
    _ chunkCount: UnsafeMutablePointer<Int32>?,
    _ maxDepth: UnsafeMutablePointer<Int32>?,
    _ candidateCount: UnsafeMutablePointer<Int32>?) -> Int32

@_silgen_name("sdie_perm_temp_required_size")
private func sdiePermTempRequiredSize(
    _ perm: UnsafePointer<UInt8>?,
    _ permSize: Int) -> Int

@_silgen_name("sdie_parse_perm_temp")
private func sdieParsePermTemp(
    _ perm: UnsafePointer<UInt8>?,
    _ permSize: Int,
    _ temp: UnsafePointer<UInt8>?,
    _ tempSize: Int,
    _ output: UnsafeMutablePointer<UInt8>?,
    _ outputCapacity: Int,
    _ outputSize: UnsafeMutablePointer<Int>?,
    _ summaryBuffer: UnsafeMutablePointer<CChar>?,
    _ summaryCapacity: Int) -> Int32

@_silgen_name("sdie_parse_perm_temp_limits")
private func sdieParsePermTempLimits(
    _ perm: UnsafePointer<UInt8>?,
    _ permSize: Int,
    _ temp: UnsafePointer<UInt8>?,
    _ tempSize: Int,
    _ maxTextures: Int,
    _ maxMeshes: Int,
    _ maxVertices: Int,
    _ maxIndices: Int,
    _ output: UnsafeMutablePointer<UInt8>?,
    _ outputCapacity: Int,
    _ outputSize: UnsafeMutablePointer<Int>?,
    _ summaryBuffer: UnsafeMutablePointer<CChar>?,
    _ summaryCapacity: Int) -> Int32

@_silgen_name("sdie_parse_catalog_entry")
private func sdieParseCatalogEntry(
    _ perm: UnsafePointer<UInt8>?,
    _ permSize: Int,
    _ entryIndex: Int32,
    _ output: UnsafeMutablePointer<UInt8>?,
    _ outputCapacity: Int,
    _ outputSize: UnsafeMutablePointer<Int>?) -> Int32

@_silgen_name("sdie_parse_chunk_header")
private func sdieParseChunkHeader(
    _ data: UnsafePointer<UInt8>?,
    _ dataSize: Int,
    _ typeId: UnsafeMutablePointer<UInt32>?,
    _ declaredSize1: UnsafeMutablePointer<UInt32>?,
    _ declaredSize2: UnsafeMutablePointer<UInt32>?,
    _ fourthWord: UnsafeMutablePointer<UInt32>?,
    _ sizesWithinPayload: UnsafeMutablePointer<Int32>?) -> Int32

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
    let loadOffset: UInt32
    let compressedLength: UInt32
    let compressedLengthBytes: UInt64
    let compressedExtra: UInt32
    let decompressedLength: UInt32
    let prefixLengthBytes: UInt64
    let qcmpOffsetBytes: UInt64
    let qcmpLengthBytes: UInt64
    let storedLengthBytes: UInt64
    let payloadRangeWithinBig: Bool?
}

struct ChunkHeaderDiagnostic: Sendable, Codable {
    let typeIdHex: String
    let declaredSize1: UInt32
    let declaredSize2: UInt32
    let fourthWord: UInt32
    let sizesWithinPayload: Bool
}

struct EmbeddedImageDiagnostic: Sendable, Codable {
    let region: String
    let type: String
    let offset: Int
    let dds: DdsSampleInfo?
}

struct DdsSampleInfo: Sendable, Codable {
    let width: UInt32
    let height: UInt32
    let mipMapCount: UInt32
    let fourCc: String
    let dxgiFormat: Int64?
}

/// One bounded real-entry sample read from a paired BIG archive. Contains
/// metadata and at most 16 payload bytes as hex; never asset contents.
struct AssetSampleDiagnostic: Identifiable, Sendable, Codable {
    var id: String { "\(archivePath)#\(entryIndex)" }
    let archivePath: String
    let entryIndex: Int
    let hashHex: String
    let payloadOffsetBytes: UInt64
    let loadOffset: UInt32
    let prefixLengthBytes: UInt64
    let prefixType: String
    let prefixFirstBytesHex: String
    let prefixChunk: ChunkHeaderDiagnostic?
    let qcmpOffsetBytes: UInt64
    let qcmpLengthBytes: UInt64
    let qcmpReadLengthBytes: UInt64
    let storedLengthBytes: UInt64
    let compressedLengthBytes: UInt64
    let compressedExtra: UInt32
    let decompressedLength: UInt32
    let decompressedOutputLength: Int?
    let isQcmp: Bool
    let qcmpMode: String
    let expectedTempLength: UInt64?
    let consumedCompressedBytes: Int?
    let qcmpMagicOffsetInEntry: Int?
    let qcmpEndian: String?
    let qcmpHeaderCompressedSize: Int64?
    let qcmpHeaderUncompressedSize: Int64?
    let decompressionSucceeded: Bool
    let recognizedType: String
    let dds: DdsSampleInfo?
    let embeddedImage: EmbeddedImageDiagnostic?
    let chunk: ChunkHeaderDiagnostic?
    let chunkTreeSummary: String?
    let firstBytesHex: String
    let error: String?
}

struct BixDiagnostic: Sendable, Codable {
    let archiveName: String
    let debugName: String
    let entriesOffsetRaw: UInt32
    let directoryOffset: UInt64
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
    let assetSamples: [AssetSampleDiagnostic]
    let warnings: [String]
    let error: String?
}

struct TextureVariantPreview: Sendable, Codable {
    let score: Int
    let interpretation: String
    let width: Int
    let height: Int
    let rgbaData: Data?
}

struct RealTexturePreview: Sendable, Codable {
    let archivePath: String
    let entryIndex: Int
    let hashHex: String
    let format: String
    let width: Int
    let height: Int
    var rgbaData: Data?
    let bc7Data: Data?
    // Raw BC blocks incl. stored mip chain (blob v8): bcFormat
    // 1=DXT1/BC1, 2=DXT3/BC2, 3=DXT5/BC3, 0=none. The renderer
    // uploads these natively; rgbaData stays as fallback/UI path.
    var bcData: Data? = nil
    var bcFormat: Int = 0
    var resourceId: UInt32 = 0
    var name: String = ""
    var validationScore: Int = 100
    var interpretation: String = "embedded"
    var isValidated: Bool { validationScore >= 60 }
    var variants: [TextureVariantPreview] = []
}

/// One real submesh extracted from a perm/temp entry. Vertices are packed
/// Float32: position xyz, uv, normal xyz (8 floats per vertex).
struct RealMesh: Sendable, Codable {
    var name: String = ""
    var resourceId: UInt32 = 0 // MeshInfo id; scene refs point here
    let archivePath: String
    let entryIndex: Int
    let hashHex: String
    let materialId: UInt32
    let diffuseTextureId: UInt32
    var textureIndex: Int // index into the global realTextures array, -1 = none
    let vertexData: Data
    let indices: [UInt32]
    let boundsMin: SIMD3<Float>
    let boundsMax: SIMD3<Float>
    /// Skinning (1.7.0): BonePalette bone names + 8 bytes per vertex
    /// (4 palette bone indices + 4 weights). Empty for rigid meshes;
    /// only kept for the player body/head to bound the cache size.
    var paletteBoneNames: [String] = []
    var skinData: Data = Data()
    var vertexCount: Int { vertexData.count / 32 }

    // Manual Codable for the extraction cache (SIMD3 is not reliably
    // Codable across Swift versions).
    private enum CodingKeys: String, CodingKey {
        case name, resourceId, archivePath, entryIndex, hashHex, materialId
        case diffuseTextureId, textureIndex, vertexData, indices
        case boundsMin, boundsMax, paletteBoneNames, skinData
    }
    init(name: String, resourceId: UInt32 = 0, archivePath: String, entryIndex: Int, hashHex: String,
         materialId: UInt32, diffuseTextureId: UInt32, textureIndex: Int,
         vertexData: Data, indices: [UInt32],
         boundsMin: SIMD3<Float>, boundsMax: SIMD3<Float>) {
        self.name = name; self.resourceId = resourceId
        self.archivePath = archivePath
        self.entryIndex = entryIndex; self.hashHex = hashHex
        self.materialId = materialId; self.diffuseTextureId = diffuseTextureId
        self.textureIndex = textureIndex; self.vertexData = vertexData
        self.indices = indices; self.boundsMin = boundsMin
        self.boundsMax = boundsMax
    }
    init(from decoder: Decoder) throws {
        let c = try decoder.container(keyedBy: CodingKeys.self)
        name = try c.decode(String.self, forKey: .name)
        resourceId = try c.decodeIfPresent(UInt32.self, forKey: .resourceId) ?? 0
        archivePath = try c.decode(String.self, forKey: .archivePath)
        entryIndex = try c.decode(Int.self, forKey: .entryIndex)
        hashHex = try c.decode(String.self, forKey: .hashHex)
        materialId = try c.decode(UInt32.self, forKey: .materialId)
        diffuseTextureId = try c.decode(UInt32.self, forKey: .diffuseTextureId)
        textureIndex = try c.decode(Int.self, forKey: .textureIndex)
        vertexData = try c.decode(Data.self, forKey: .vertexData)
        indices = try c.decode([UInt32].self, forKey: .indices)
        let lo = try c.decode([Float].self, forKey: .boundsMin)
        let hi = try c.decode([Float].self, forKey: .boundsMax)
        boundsMin = SIMD3(lo.first ?? 0, lo.dropFirst().first ?? 0, lo.dropFirst(2).first ?? 0)
        boundsMax = SIMD3(hi.first ?? 0, hi.dropFirst().first ?? 0, hi.dropFirst(2).first ?? 0)
        paletteBoneNames = try c.decodeIfPresent([String].self, forKey: .paletteBoneNames) ?? []
        skinData = try c.decodeIfPresent(Data.self, forKey: .skinData) ?? Data()
    }
    func encode(to encoder: Encoder) throws {
        var c = encoder.container(keyedBy: CodingKeys.self)
        try c.encode(name, forKey: .name)
        try c.encode(resourceId, forKey: .resourceId)
        try c.encode(archivePath, forKey: .archivePath)
        try c.encode(entryIndex, forKey: .entryIndex)
        try c.encode(hashHex, forKey: .hashHex)
        try c.encode(materialId, forKey: .materialId)
        try c.encode(diffuseTextureId, forKey: .diffuseTextureId)
        try c.encode(textureIndex, forKey: .textureIndex)
        try c.encode(vertexData, forKey: .vertexData)
        try c.encode(indices, forKey: .indices)
        try c.encode([boundsMin.x, boundsMin.y, boundsMin.z], forKey: .boundsMin)
        try c.encode([boundsMax.x, boundsMax.y, boundsMax.z], forKey: .boundsMax)
        try c.encode(paletteBoneNames, forKey: .paletteBoneNames)
        try c.encode(skinData, forKey: .skinData)
    }
}

/// One model reference of a scene chunk (0x7480E00B).
struct SceneRef: Sendable, Codable {
    var modelId: UInt32
    var name: String
}

/// One placed instance: row-vector 4x4 matrix (translation m[12..14],
/// game axes x/y ground, z up) + local bbox (min xyz, max xyz).
struct SceneInstance: Sendable, Codable {
    var id: UInt32
    var w1: UInt32
    var w2: UInt32 // 0 = prop, 15 = geo/merged
    var refIndex: Int
    var matrix: [Float]
    var box: [Float]
}

/// Original world placement of one area (NP_NIGHTMARKET_04 slice).
struct SceneData: Sendable, Codable {
    var name: String
    var resourceId: UInt32
    var worldBBox: [Float]
    var sizeFormulaOk: Bool
    var refs: [SceneRef]
    var instances: [SceneInstance]
    var entryIndex: Int = -1
}

/// One scene cell of the full city catalog (1.9.0): metadata only,
/// instances/meshes/textures decode on demand near the player.
struct CatalogSceneData: Sendable, Codable {
    var name: String
    var resourceId: UInt32
    var entryIndex: Int
    var worldBBox: [Float]
    var instanceCount: Int
    var refModelIds: [UInt32]
}

/// Full Game.big catalog: every scene cell (970 offline-verified),
/// global mesh/texture id -> entry indexes and the BIX entry table
/// the on-demand streamer decodes from.
struct CityCatalogData: Sendable, Codable {
    var scenes: [CatalogSceneData] = []
    var meshEntryById: [String: Int] = [:]
    var textureEntryById: [String: Int] = [:]
    var gameEntries: [BixEntryDiagnostic] = []
    var gameBigRelativePath: String = ""
    var cataloguedEntries: Int = 0
    var isComplete: Bool { scenes.count > 900 && !gameEntries.isEmpty }
}

/// One Game.big entry decoded on demand by the city streamer.
struct StreamedCityEntry: Sendable {
    var entryIndex: Int
    var scenes: [SceneData]
    var meshes: [RealMesh]
    var textures: [RealTexturePreview]
}

struct AssetExtractionStats: Sendable, Codable {
    var qcmpSuccesses = 0
    var chunkSummaries: [String] = []
    var modelCandidates = 0
    var textureDescriptors = 0
    var materialChunks = 0
    var streamChunks = 0
    var meshInfoChunks = 0
    var skeletonChunks = 0
    var permTempSummaries: [String] = []
    var loadedTextureDescriptions: [String] = []
    var meshDescriptions: [String] = []
    var materialSlotDescriptions: [String] = []
    var diffuseMapped: Int { realMeshes.filter { $0.textureIndex >= 0 }.count }
    var realMeshes: [RealMesh] = []
    var scenes: [SceneData] = []
    /// Havok animation (1.7.0): BasicMale skeleton chunk
    /// (Characters#876) and named clip chunks (Animation#664/#819),
    /// stored whole; decoded by the C++ HavokAnim module at runtime.
    var skeletonChunk: Data? = nil
    /// BasicFemale rig (same Characters#876 entry, same bone
    /// names/order, female proportions). Female NPC meshes are
    /// authored against it; skinning them with BasicMale stretched
    /// fingers/arms into spikes (2.3.0 offline-verified).
    var femaleSkeletonChunk: Data? = nil
    var animationChunks: [String: Data] = [:]
    /// RoadNetwork chunk (Game#569, 2.1.0) for lane traffic.
    var roadChunk: Data? = nil
    /// Vehicle property sets payload (Global#421, FINAL RESET
    /// Vehicle/Traffic): 4,821 property sets incl. 181 vehicle
    /// handling sets, 47 vehicle spawnsets, 342 physical
    /// vehicles; converted by engine/core VehicleData.cpp.
    /// Without it traffic stays inert (no invented fallback).
    var vehicleDataPayload: Data? = nil
    /// German localization chunks (UI.big german_*, 2.1.0).
    var localizedChunks: [String: Data] = [:]
    /// Original Scaleform GFx movie chunks by name (UI.big
    /// chunk 0x442A39D9), whole-chunk like localizedChunks.
    /// Translated by core GfxMovie (display-list evaluator);
    /// Hud/MainMenu/PauseMenu/MinimapIcons/WorldMap/Loading/
    /// GfxFontLib plus the movies Hud/MainMenu import
    /// (RaceHud, CombatMeter, Buff, RadioStations,
    /// GameplayHelp, FullscreenFX, AccordionMenu). No movie
    /// ships in the repo; all bytes come from the user's
    /// UI.big at scan time.
    var gfxChunks: [String: Data] = [:]
    /// Global MeshInfo id -> Game.big entry index, built from every
    /// decoded entry; scene refs resolve through it (lazy decode).
    var meshEntryByResourceId: [String: Int] = [:]
    /// Full city catalog (1.9.0) for seamless streaming.
    var cityCatalog = CityCatalogData()
    /// UI texture name -> UI.big entry (minimap tiles/HUD, 1.9.0).
    var uiTextureEntryByName: [String: Int] = [:]
    var uiEntries: [BixEntryDiagnostic] = []
    var uiBigRelativePath: String = ""
    var realVertices: Int { realMeshes.reduce(0) { $0 + $1.vertexCount } }
    var realIndices: Int { realMeshes.reduce(0) { $0 + $1.indices.count } }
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
    let duplicateArchiveFiles: [String]
    let files: [GameDataFileItem]
    let truncatedFileList: Bool
}

/// Thread-safe bounded cache for decoded UI textures (2.3 UI).
/// The decoder closure runs on background queues.
final class UITextureCacheBox: @unchecked Sendable {
    private var storage: [String: RealTexturePreview] = [:]
    private let lock = NSLock()
    func get(_ name: String) -> RealTexturePreview? {
        lock.lock(); defer { lock.unlock() }
        return storage[name]
    }
    func set(_ name: String, _ texture: RealTexturePreview) {
        lock.lock(); defer { lock.unlock() }
        if storage.count >= 96 { storage.removeAll() }
        storage[name] = texture
    }
}

@MainActor
final class GameDataImportModel: ObservableObject {
    @Published var isImporterPresented = false
    @Published var isScanning = false
    @Published var status = "No game folder selected yet."
    @Published var errorMessage: String?
    @Published var result: GameDataScanResult?
    @Published var selectedFolderName: String?
    @Published var realTextures: [RealTexturePreview] = []
    @Published var extractionStats = AssetExtractionStats()
    @Published var textureSearchStatus = "Searching for real Sleeping Dogs textures…"
    @Published var scanProgress: Double = 0
    @Published var scanStage = ""
    @Published var loadedFromCache = false
    private var scanWorkTask: Task<ScanOutcome, Never>?
    private var cachedCityStreamer:
        ((Int, Set<UInt32>?) -> StreamedCityEntry?)?
    private var cachedCityStreamerKey = ""
    private var lastProgressUpdate = Date.distantPast
    /// Decoded UI textures by name (2.3 UI perf): the loading
    /// background alone is 2048x1024; decoding its entry on every
    /// menu open would hitch. Bounded: names are a fixed UI set
    /// plus minimap tiles, evicted wholesale past the cap.
    private let uiTextureCache = UITextureCacheBox()

    /// Cancels the background scan immediately; the game stays playable
    /// and whatever was already extracted (or cached) remains usable.
    func cancelScan() {
        scanWorkTask?.cancel()
        scanStage = "Cancelling scan…"
    }

    private let bookmarkKey = "sleepingDogsGameDataFolderBookmark"
    private var selectedFolderURL: URL?
    private var selectedSecurityScopedURL: URL?
    private var didRestoreBookmark = false
    private var didStartAutomatically = false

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

    func startAutomaticallyIfNeeded() {
        guard !didStartAutomatically else { return }
        didStartAutomatically = true
        // Instant start from the extraction cache: real textures/meshes
        // and the diagnostic report are available immediately, no scan
        // blocks the game. Rescan refreshes the cache in background.
        if loadExtractionCache() {
            status = "Loaded real assets from cache. Tap Rescan in Game Data to refresh."
            textureSearchStatus = "\(realTextures.count) real textures · \(extractionStats.realMeshes.count) real meshes · Diffuse mapped \(extractionStats.diffuseMapped) (cache)"
            return
        }
        status = "Auto-scan: checking Documents/SleepingDogs and Documents…"
        if scanAppFolder(automatic: true) {
            return
        }
        restoreSavedFolderIfNeeded()
        if !isScanning && result == nil {
            status = "No SleepingDogs folder found automatically. Copy SleepingDogs into the SD Engine folder in Files, then reopen the app or tap Scan app folder."
            textureSearchStatus = "No game data found yet — no real texture loaded."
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
    @discardableResult
    func scanAppFolder(automatic: Bool = false) -> Bool {
        guard !isImporterPresented, activePickerDelegate == nil else {
            status = "Close the picker before scanning the app folder."
            return false
        }
        guard !isScanning else {
            status = "A scan is already running. Please wait for it to finish."
            return true
        }
        guard let documentsURL = FileManager.default.urls(
            for: .documentDirectory,
            in: .userDomainMask).first else {
            errorMessage = "The SD Engine documents folder could not be found."
            status = "App folder scan could not start."
            return false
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
            return true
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
            return true
        }

        if !automatic {
            errorMessage = "No SleepingDogs folder was found in the SD Engine app folder. In the Files app, copy or move your SleepingDogs folder into the SD Engine folder, then tap Scan app folder again."
        }
        status = "SleepingDogs was not found in Documents/SleepingDogs or Documents yet."
        textureSearchStatus = "No game data found yet — no real texture loaded."
        return false
    }

    /// Game folder for on-demand city streaming: the scanned folder,
    /// else Documents/SleepingDogs (Burhan's layout), else the saved
    /// bookmark. Works on cache starts without a rescan.
    func resolveGameFolderURL() -> URL? {
        if let selectedFolderURL { return selectedFolderURL }
        let fileManager = FileManager.default
        if let documents = fileManager.urls(
            for: .documentDirectory, in: .userDomainMask).first {
            let nested = documents.appendingPathComponent(
                "SleepingDogs", isDirectory: true)
            if fileManager.fileExists(
                atPath: nested.appendingPathComponent("Game.big").path) {
                return nested
            }
            if fileManager.fileExists(
                atPath: documents.appendingPathComponent("Game.big").path) {
                return documents
            }
        }
        if let bookmark = UserDefaults.standard.data(forKey: bookmarkKey) {
            var isStale = false
            if let url = try? URL(
                resolvingBookmarkData: bookmark, options: [.withoutUI],
                relativeTo: nil, bookmarkDataIsStale: &isStale) {
                return url
            }
        }
        return nil
    }

    /// On-demand Game.big entry decoder for seamless city streaming
    /// (1.9.0). Call from a background queue; returns scene data,
    /// the wanted meshes and their diffuse textures for one entry.
    func makeCityStreamer()
        -> ((Int, Set<UInt32>?) -> StreamedCityEntry?)?
    {
        let catalog = extractionStats.cityCatalog
        guard catalog.isComplete, let rootURL = resolveGameFolderURL()
        else { return nil }
        let key = "\(catalog.scenes.count)#\(rootURL.path)"
        if key == cachedCityStreamerKey, let cachedCityStreamer {
            return cachedCityStreamer
        }
        var entriesBySize: [UInt32: [BixEntryDiagnostic]] = [:]
        for entry in catalog.gameEntries {
            entriesBySize[entry.decompressedLength, default: []]
                .append(entry)
        }
        let streamer: (Int, Set<UInt32>?) -> StreamedCityEntry? = {
            entryIndex, wantedMeshIds in
            Self.decodeCityEntry(
                rootURL: rootURL, catalog: catalog,
                entriesBySize: entriesBySize, entryIndex: entryIndex,
                wantedMeshIds: wantedMeshIds)
        }
        cachedCityStreamer = streamer
        cachedCityStreamerKey = key
        return streamer
    }

    /// UI texture decoder by name (minimap tile, HUD ring/icons):
    /// snapshot closure, safe to call from a background queue.
    func makeUITextureDecoder()
        -> ((String) -> RealTexturePreview?)?
    {
        guard !extractionStats.uiEntries.isEmpty,
              let rootURL = resolveGameFolderURL() else { return nil }
        let extracted = realTextures
        let entryByName = extractionStats.uiTextureEntryByName
        var catalog = CityCatalogData()
        catalog.gameEntries = extractionStats.uiEntries
        catalog.gameBigRelativePath = extractionStats.uiBigRelativePath
        var entriesBySize: [UInt32: [BixEntryDiagnostic]] = [:]
        for entry in catalog.gameEntries {
            entriesBySize[entry.decompressedLength, default: []]
                .append(entry)
        }
        let cache = uiTextureCache
        return { name in
            if let cached = cache.get(name) { return cached }
            let existing = extracted.first { $0.name == name }
            // Prefer the catalogued entry: an extracted texture with
            // the same name can be a bad decode (SD_LOGO in entry
            // 157 is format-0 noise; the DXT5 logo is entry 265,
            // recorded first via the priority list).
            if let entryIndex = entryByName[name],
               existing?.entryIndex != entryIndex,
               let decoded = Self.decodeCityEntry(
                   rootURL: rootURL, catalog: catalog,
                   entriesBySize: entriesBySize, entryIndex: entryIndex,
                   wantedMeshIds: nil)?.textures.first(
                       where: { $0.name == name }) {
                cache.set(name, decoded)
                return decoded
            }
            if let existing {
                cache.set(name, existing)
                return existing
            }
            guard let entryIndex = entryByName[name] else { return nil }
            let decoded = Self.decodeCityEntry(
                rootURL: rootURL, catalog: catalog,
                entriesBySize: entriesBySize, entryIndex: entryIndex,
                wantedMeshIds: nil)?.textures.first { $0.name == name }
            if let decoded { cache.set(name, decoded) }
            return decoded
        }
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

    private var slotFrequencySummary: String {
        var counts: [String: Int] = [:]
        for description in extractionStats.materialSlotDescriptions {
            let type = String(description.prefix(10))
            counts[type, default: 0] += 1
        }
        if counts.isEmpty { return "none" }
        return counts.sorted { $0.value > $1.value }.prefix(12)
            .map { "\($0.key):\($0.value)" }.joined(separator: ", ")
    }

    var diagnosticReportText: String? {
        guard let result else { return nil }
        var lines: [String] = [
            "Sleeping Dogs game-data diagnostic report",
            "Generated by SD Engine 1.1.0 (build 38)",
            "Contains file names, sizes, BIX metadata and bounded asset-sample metadata (max 16 payload bytes as hex per sample); no asset contents.",
            "",
            "Visual extraction summary:",
            "- Scenes: " + (extractionStats.scenes.isEmpty ? "none" : extractionStats.scenes.map { "\($0.name) entry=\($0.entryIndex) refs=\($0.refs.count) instances=\($0.instances.count) formula=\($0.sizeFormulaOk)" }.joined(separator: "; ")),
            "- Real textures: \(realTextures.count) (validated \(realTextures.filter { $0.isValidated }.count)) · Real meshes: \(extractionStats.realMeshes.count) · Diffuse mapped: \(extractionStats.diffuseMapped)/\(extractionStats.realMeshes.count) · QCMP successes: \(extractionStats.qcmpSuccesses)",
            "- City catalog: scenes=\(extractionStats.cityCatalog.scenes.count) instances=\(extractionStats.cityCatalog.scenes.reduce(0) { $0 + $1.instanceCount }) meshIds=\(extractionStats.cityCatalog.meshEntryById.count) textureIds=\(extractionStats.cityCatalog.textureEntryById.count) entries=\(extractionStats.cityCatalog.gameEntries.count) catalogued=\(extractionStats.cityCatalog.cataloguedEntries) complete=\(extractionStats.cityCatalog.isComplete)",
            "- Havok animation: skeleton=\(extractionStats.skeletonChunk.map { "\($0.count) bytes" } ?? "missing") clips=\(extractionStats.animationChunks.keys.sorted().joined(separator: ",")) skinnedMeshes=\(extractionStats.realMeshes.filter { !$0.skinData.isEmpty }.count)",
            "- Real textures (perm/temp pairs): " + (realTextures.isEmpty ? "none" : realTextures.prefix(8).map { "\($0.name.isEmpty ? $0.format : $0.name)=\($0.validationScore):\($0.interpretation) [\($0.variants.map { "\($0.score):\($0.interpretation)" }.joined(separator: " | "))]" }.joined(separator: "; ")),
            "- Material slot frequencies: " + slotFrequencySummary,
            "- Texture names: " + (realTextures.isEmpty ? "none" : realTextures.map { $0.name.isEmpty ? "\($0.archivePath)#\($0.entryIndex)" : $0.name }.joined(separator: ", ")),
            "- Meshes: " + (extractionStats.meshDescriptions.isEmpty ? "none" : extractionStats.meshDescriptions.prefix(24).joined(separator: " | ")),
            "- Material slots: " + (extractionStats.materialSlotDescriptions.isEmpty ? "none" : extractionStats.materialSlotDescriptions.prefix(32).joined(separator: ", ")),
            "- First perm/temp notes: " + (extractionStats.permTempSummaries.isEmpty ? "none" : extractionStats.permTempSummaries.prefix(6).joined(separator: " | ")),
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
        lines.append("Duplicate archive files excluded from totals/search (not deleted):")
        lines.append(contentsOf: result.duplicateArchiveFiles.isEmpty ? ["- none"] : result.duplicateArchiveFiles.map { "- \($0)" })
        lines.append("")
        lines.append("Perm/temp extraction:")
        lines.append("- QCMP successes: \(extractionStats.qcmpSuccesses)")
        lines.append("- Texture descriptors: \(extractionStats.textureDescriptors), loaded textures: \(realTextures.count)")
        for description in extractionStats.loadedTextureDescriptions {
            lines.append("  texture \(description)")
        }
        lines.append("- Material chunks: \(extractionStats.materialChunks), stream chunks: \(extractionStats.streamChunks), meshInfo chunks: \(extractionStats.meshInfoChunks), skeleton chunks: \(extractionStats.skeletonChunks)")
        lines.append("- Real meshes: \(extractionStats.realMeshes.count), vertices: \(extractionStats.realVertices), indices: \(extractionStats.realIndices), diffuse mapped: \(extractionStats.diffuseMapped)")
        lines.append("- Material slot types/ids (first 64): " + extractionStats.materialSlotDescriptions.prefix(64).joined(separator: ", "))
        for description in extractionStats.meshDescriptions {
            lines.append("  mesh \(description)")
        }
        for summary in extractionStats.permTempSummaries.prefix(40) {
            lines.append("  \(summary)")
        }
        lines.append("")
        lines.append("Archive diagnostics:")
        for probe in result.headerProbes {
            lines.append("- \(probe.relativePath): \(probe.detail)")
            if let bix = probe.bix {
                lines.append("  archiveName=\(bix.archiveName) debugName=\(bix.debugName) entriesOffsetRaw=\(bix.entriesOffsetRaw) directoryOffset=\(bix.directoryOffset) declaredEntries=\(bix.declaredEntryCount) parsedEntries=\(bix.parsedEntryCount) directoryBytes=\(bix.directoryBytes) trailingBytes=\(bix.trailingBytes)")
                lines.append("  pairedBig=\(bix.pairedBigPath ?? "none") pairedBigBytes=\(bix.pairedBigSizeBytes.map(String.init) ?? "unknown") outsideBig=\(bix.entriesOutsideBig) duplicateHashes=\(bix.duplicateHashEntries)")
                for entry in bix.firstEntries {
                    lines.append("  entry[\(entry.index)] raw=\(entry.rawWords.map { String(format: "0x%08X", $0) }.joined(separator: ",")) hash=\(entry.hashHex) offsetWords=\(entry.payloadOffsetWords) offsetBytes=\(entry.payloadOffsetBytes) loadOffset=\(entry.loadOffset) compressed=\(entry.compressedLength) compressedExtra=\(entry.compressedExtra) decompressed=\(entry.decompressedLength)")
                }
                for sample in bix.assetSamples {
                    lines.append("  sample[\(sample.entryIndex)] archive=\(sample.archivePath) hash=\(sample.hashHex) offset=\(sample.payloadOffsetBytes) loadOffset=\(sample.loadOffset) prefixLength=\(sample.prefixLengthBytes) prefixType=\(sample.prefixType) prefixFirstBytes=\(sample.prefixFirstBytesHex) qcmpOffset=\(sample.qcmpOffsetBytes) qcmpLength=\(sample.qcmpLengthBytes) qcmpReadLength=\(sample.qcmpReadLengthBytes) storedLength=\(sample.storedLengthBytes) compressed=\(sample.compressedLengthBytes) compressedExtra=\(sample.compressedExtra) decompressed=\(sample.decompressedLength) outputLength=\(sample.decompressedOutputLength.map(String.init) ?? "n/a") qcmp=\(sample.isQcmp ? "yes" : "no") qcmpMode=\(sample.qcmpMode) expectedTemp=\(sample.expectedTempLength.map(String.init) ?? "n/a") consumed=\(sample.consumedCompressedBytes.map(String.init) ?? "n/a") magicOffsetInEntry=\(sample.qcmpMagicOffsetInEntry.map(String.init) ?? "none") endian=\(sample.qcmpEndian ?? "n/a") headerCompressed=\(sample.qcmpHeaderCompressedSize.map(String.init) ?? "n/a") headerUncompressed=\(sample.qcmpHeaderUncompressedSize.map(String.init) ?? "n/a") decompressedOK=\(sample.decompressionSucceeded ? "yes" : "no") type=\(sample.recognizedType) firstBytes=\(sample.firstBytesHex)")
                    if let chunk = sample.prefixChunk {
                        lines.append("    prefixChunk typeId=\(chunk.typeIdHex) declaredSize1=\(chunk.declaredSize1) declaredSize2=\(chunk.declaredSize2) fourthWord=\(chunk.fourthWord) sizesWithinPayload=\(chunk.sizesWithinPayload)")
                    }
                    if let chunk = sample.chunk {
                        lines.append("    chunk typeId=\(chunk.typeIdHex) declaredSize1=\(chunk.declaredSize1) declaredSize2=\(chunk.declaredSize2) fourthWord=\(chunk.fourthWord) sizesWithinPayload=\(chunk.sizesWithinPayload)")
                    }
                    if let tree = sample.chunkTreeSummary {
                        lines.append("    chunkTree \(tree)")
                    }
                    if let embedded = sample.embeddedImage {
                        lines.append("    embeddedImage region=\(embedded.region) type=\(embedded.type) offset=\(embedded.offset)")
                        if let dds = embedded.dds {
                            lines.append("    embeddedDds width=\(dds.width) height=\(dds.height) mipmaps=\(dds.mipMapCount) fourCC=\(dds.fourCc) dxgiFormat=\(dds.dxgiFormat.map(String.init) ?? "none")")
                        }
                    }
                    if let dds = sample.dds {
                        lines.append("    dds width=\(dds.width) height=\(dds.height) mipmaps=\(dds.mipMapCount) fourCC=\(dds.fourCc) dxgiFormat=\(dds.dxgiFormat.map(String.init) ?? "none")")
                    }
                    if let error = sample.error {
                        lines.append("    sampleError: \(error)")
                    }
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
        scanProgress = 0
        scanStage = "Starting scan…"
        errorMessage = nil
        status = "Scanning \(url.lastPathComponent) read-only… (game stays playable)"

        // Start security-scoped access synchronously, before the detached
        // scan is scheduled, so a picker grant (especially the HKShip.exe
        // file grant) can never lapse between selection and scanning. The
        // detached scan starts access again for its own duration; the
        // counts are balanced by matching stops.
        let didStartRootAccess = url.startAccessingSecurityScopedResource()
        let didStartScopedAccess =
            securityScopedURL?.startAccessingSecurityScopedResource() ?? false

        Task {
            // Utility priority + hard budgets: the scan must never starve
            // rendering/input again (1.1.0 appeared frozen on device).
            let work = Task.detached(priority: .utility) { [weak self] in
                Self.scanFolder(url, securityScopedURL: securityScopedURL) { progress, stage in
                    Task { @MainActor [weak self] in
                        guard let self, self.isScanning else { return }
                        let now = Date()
                        guard progress >= 1 || now.timeIntervalSince(self.lastProgressUpdate) > 0.25
                        else { return }
                        self.lastProgressUpdate = now
                        self.scanProgress = progress
                        self.scanStage = stage
                    }
                }
            }
            scanWorkTask = work
            let scanOutcome = await work.value
            scanWorkTask = nil

            if didStartScopedAccess {
                securityScopedURL?.stopAccessingSecurityScopedResource()
            }
            if didStartRootAccess {
                url.stopAccessingSecurityScopedResource()
            }
            isScanning = false
            scanProgress = 1
            switch scanOutcome {
            case .success(let scanResult, let previews, let stats):
                result = scanResult
                realTextures = previews
                extractionStats = stats
                textureSearchStatus = previews.isEmpty
                    ? "Scan complete, but no perm/temp pair texture was decoded in the bounded search."
                    : "\(previews.count) real textures · \(stats.realMeshes.count) real meshes · Diffuse mapped \(stats.diffuseMapped) · \(stats.qcmpSuccesses) QCMP successes"
                selectedFolderName = scanResult.folderName
                status = "Scan complete. Files were read in place; nothing was copied or changed."
                if shouldSaveBookmark {
                    saveBookmark(for: url)
                }
                saveExtractionCache(result: scanResult, previews: previews, stats: stats)
            case .failure(let message):
                errorMessage = message
                status = message == "cancelled"
                    ? "Scan cancelled. Game stays playable; cached assets remain usable."
                    : "Scan failed."
            }
        }
    }

    private struct ExtractionCache: Codable {
        var version: Int
        var result: GameDataScanResult
        var previews: [RealTexturePreview]
        var stats: AssetExtractionStats
    }

    // v34 (FINAL RESET Vehicle/Traffic): Global#421 vehicle
    // property payload; older caches lack it, so the scan must
    // rerun once. (v33: vehicle priority entries + raw BC.)
    private var cacheURL: URL? {
        FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)
            .first?.appendingPathComponent("sdie-extraction-cache-v34.json")
    }

    private func loadExtractionCache() -> Bool {
        guard let cacheURL,
              let data = try? Data(contentsOf: cacheURL),
              let cache = try? JSONDecoder().decode(ExtractionCache.self, from: data),
              cache.version == 35, !cache.previews.isEmpty || !cache.stats.realMeshes.isEmpty
        else { return false }
        result = cache.result
        realTextures = cache.previews
        extractionStats = cache.stats
        selectedFolderName = cache.result.folderName
        loadedFromCache = true
        return true
    }

    private func saveExtractionCache(result: GameDataScanResult,
                                     previews: [RealTexturePreview],
                                     stats: AssetExtractionStats) {
        guard let cacheURL else { return }
        // Variants are diagnostic thumbnails; caching them bloats
        // the JSON (already ~120 MB with 868 meshes). Strip them.
        let cachedPreviews = previews.prefix(576).map { preview in
            var copy = preview
            copy.variants = []
            // BC blocks are 4-8x smaller than decoded RGBA and
            // are what the renderer uploads; keep RGBA only for
            // UI textures (HUD/minimap images read rgbaData).
            if copy.bcData != nil,
               !copy.archivePath.lowercased().contains("ui") {
                copy.rgbaData = nil
            }
            return copy
        }
        let cache = ExtractionCache(version: 35, result: result,
                                    previews: Array(cachedPreviews),
                                    stats: stats)
        Task.detached(priority: .utility) {
            if let data = try? JSONEncoder().encode(cache) {
                try? data.write(to: cacheURL, options: .atomic)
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
        case success(GameDataScanResult, [RealTexturePreview], AssetExtractionStats)
        case failure(String)
    }

    nonisolated private static func scanFolder(
        _ rootURL: URL,
        securityScopedURL: URL?,
        progress: @escaping @Sendable (Double, String) -> Void = { _, _ in }
    ) -> ScanOutcome {
        progress(0.02, "Reading folder…")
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

        var notes: [String] = []
        // Deduplicate identical BIG/BIX archive files (same file name and
        // size) found both in Documents root and in SleepingDogs. Prefer
        // the SleepingDogs copy. Duplicates stay on disk and are listed in
        // the report, but are excluded from totals, categories and search.
        var archiveGroups: [String: [GameDataFileItem]] = [:]
        for file in allFiles where file.category == "BIG archives" || file.category == "BIX indexes" {
            let name = (file.relativePath as NSString).lastPathComponent.lowercased()
            archiveGroups["\(name)|\(file.sizeBytes)", default: []].append(file)
        }
        var duplicateArchiveFiles: [String] = []
        for group in archiveGroups.values where group.count > 1 {
            let sortedGroup = group.sorted {
                let leftPreferred = $0.relativePath.lowercased().hasPrefix("sleepingdogs/")
                let rightPreferred = $1.relativePath.lowercased().hasPrefix("sleepingdogs/")
                if leftPreferred != rightPreferred { return leftPreferred }
                return $0.relativePath.count < $1.relativePath.count
            }
            duplicateArchiveFiles.append(contentsOf: sortedGroup.dropFirst().map(\.relativePath))
        }
        duplicateArchiveFiles.sort()
        if !duplicateArchiveFiles.isEmpty {
            let duplicates = Set(duplicateArchiveFiles)
            allFiles.removeAll { duplicates.contains($0.relativePath) }
            totalFiles = allFiles.count
            totalSize = allFiles.reduce(0) { $0 + $1.sizeBytes }
            categoryCounts = [:]
            categorySizes = [:]
            for file in allFiles {
                categoryCounts[file.category, default: 0] += 1
                categorySizes[file.category, default: 0] += file.sizeBytes
            }
            notes.append("Duplicate BIG/BIX archive files were excluded from totals and texture search; they were not deleted.")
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

        if Task.isCancelled { return .failure("cancelled") }
        progress(0.08, "Extracting real character, city and vehicle assets…")
        let probeResult = headerProbes(rootURL: rootURL, files: sortedFiles,
                                       progress: progress)
        if Task.isCancelled { return .failure("cancelled") }
        progress(1, "Scan complete")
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
            headerProbes: probeResult.probes,
            duplicateArchiveFiles: duplicateArchiveFiles,
            files: sortedFiles,
            truncatedFileList: totalFiles > storedFileLimit),
            probeResult.previews, probeResult.stats)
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
        files: [GameDataFileItem],
        progress: @escaping @Sendable (Double, String) -> Void = { _, _ in })
        -> (probes: [GameDataHeaderProbe], previews: [RealTexturePreview],
            stats: AssetExtractionStats)
    {
        var bigByStem: [String: GameDataFileItem] = [:]
        for file in files where file.category == "BIG archives" {
            let name = (file.relativePath as NSString).lastPathComponent.lowercased()
            bigByStem[String(name.dropLast(4))] = file
        }

        // World/character/vehicle textures first, UI last so the playable
        // test zone gets environment textures instead of UI icons.
        func archivePriority(_ file: GameDataFileItem) -> Int {
            let name = (file.relativePath as NSString).lastPathComponent.lowercased()
            switch name {
            // Character first: Burhan wants the Sleeping Dogs character
            // as the player figure as early as possible.
            case "characters.bix", "characters.big": return 0
            case "game.bix", "game.big": return 1
            case "vehicles.bix", "vehicles.big": return 2
            case "global.bix", "global.big": return 3
            case "seekfreeboot.bix", "seekfreeboot.big": return 4
            case "charactershd.bix", "charactershd.big": return 5
            case "animation.bix", "animation.big": return 6
            case "ui.bix", "ui.big": return 7
            default: return file.category == "BIX indexes" ? 8 : 9
            }
        }
        let archiveFiles = files.filter {
            $0.category == "BIG archives" || $0.category == "BIX indexes"
        }.sorted {
            let left = archivePriority($0)
            let right = archivePriority($1)
            return left != right ? left < right
                : $0.relativePath.localizedStandardCompare($1.relativePath) == .orderedAscending
        }.prefix(32)

        var probes: [GameDataHeaderProbe] = []
        var previews: [RealTexturePreview] = []
        var stats = AssetExtractionStats()
        let bixTotal = max(1, archiveFiles.filter { $0.category == "BIX indexes" }.count)
        var bixDone = 0
        for file in archiveFiles {
            if Task.isCancelled { break }
            if file.category == "BIX indexes" {
                progress(0.08 + 0.87 * Double(bixDone) / Double(bixTotal),
                         "Extracting \(file.relativePath)…")
                bixDone += 1
            }
            let url = rootURL.appendingPathComponent(file.relativePath)
            do {
                let handle = try FileHandle(forReadingFrom: url)
                defer { try? handle.close() }
                if file.category == "BIX indexes" {
                    let name = (file.relativePath as NSString).lastPathComponent.lowercased()
                    let pairedBig = bigByStem[String(name.dropLast(4))]
                    // Extraction only from the four asset archives that
                    // matter for gameplay; the rest is header diagnostics.
                    let stem = String(name.dropLast(4))
                    let extractionArchives: Set<String> = [
                        "characters", "game", "vehicles", "charactershd",
                        "global", "seekfreeboot", "ui", "animation"]
                    // Animation carries no textures; budget 1 is the
                    // sentinel that enables clip extraction (its
                    // per-archive texture cap is 0).
                    let textureBudget = stem == "animation" ? 1
                        : extractionArchives.contains(stem)
                        ? max(0, 576 - previews.count) : 0
                    let parsed = try parseBix(
                        rootURL: rootURL,
                        file: file,
                        pairedBig: pairedBig,
                        handle: handle,
                        textureBudget: textureBudget,
                        progress: progress)
                    probes.append(parsed.probe)
                    previews.append(contentsOf: parsed.previews)
                    // Remap mesh texture indexes to the global texture array.
                    let textureOffset = previews.count - parsed.previews.count
                    var mergedMeshes = parsed.stats.realMeshes
                    for index in mergedMeshes.indices
                    where mergedMeshes[index].textureIndex >= 0 {
                        mergedMeshes[index].textureIndex += textureOffset
                    }
                    stats.qcmpSuccesses += parsed.stats.qcmpSuccesses
                    stats.modelCandidates += parsed.stats.modelCandidates
                    stats.chunkSummaries.append(contentsOf: parsed.stats.chunkSummaries)
                    stats.textureDescriptors += parsed.stats.textureDescriptors
                    stats.materialChunks += parsed.stats.materialChunks
                    stats.streamChunks += parsed.stats.streamChunks
                    stats.meshInfoChunks += parsed.stats.meshInfoChunks
                    stats.skeletonChunks += parsed.stats.skeletonChunks
                    stats.permTempSummaries.append(contentsOf: parsed.stats.permTempSummaries)
                    stats.loadedTextureDescriptions.append(contentsOf: parsed.stats.loadedTextureDescriptions)
                    stats.meshDescriptions.append(contentsOf: parsed.stats.meshDescriptions)
                    stats.materialSlotDescriptions.append(contentsOf: parsed.stats.materialSlotDescriptions)
                    stats.scenes.append(contentsOf: parsed.stats.scenes)
                    if !parsed.stats.cityCatalog.scenes.isEmpty {
                        stats.cityCatalog = parsed.stats.cityCatalog
                    }
                    if !parsed.stats.uiEntries.isEmpty {
                        stats.uiTextureEntryByName =
                            parsed.stats.uiTextureEntryByName
                        stats.uiEntries = parsed.stats.uiEntries
                        stats.uiBigRelativePath =
                            parsed.stats.uiBigRelativePath
                    }
                    if stats.roadChunk == nil {
                        stats.roadChunk = parsed.stats.roadChunk
                    }
                    if stats.vehicleDataPayload == nil {
                        stats.vehicleDataPayload =
                            parsed.stats.vehicleDataPayload
                    }
                    if stats.skeletonChunk == nil {
                        stats.skeletonChunk = parsed.stats.skeletonChunk
                    }
                    if stats.femaleSkeletonChunk == nil {
                        stats.femaleSkeletonChunk =
                            parsed.stats.femaleSkeletonChunk
                    }
                    for (name, data) in parsed.stats.localizedChunks
                    where stats.localizedChunks[name] == nil {
                        stats.localizedChunks[name] = data
                    }
                    for (clipName, clipData) in parsed.stats.animationChunks
                    where stats.animationChunks[clipName] == nil {
                        stats.animationChunks[clipName] = clipData
                    }
                    for (id, entryIndex) in parsed.stats.meshEntryByResourceId
                    where stats.meshEntryByResourceId[id] == nil {
                        stats.meshEntryByResourceId[id] = entryIndex
                    }
                    if stats.realMeshes.count < 3200 {
                        stats.realMeshes.append(contentsOf: mergedMeshes.prefix(3200 - stats.realMeshes.count))
                    }
                } else {
                    let sample = try handle.read(upToCount: 16) ?? Data()
                    let hex = sample.map { String(format: "%02X", $0) }.joined(separator: " ")
                    probes.append(GameDataHeaderProbe(
                        relativePath: file.relativePath,
                        detail: "BIG payload; first bytes: \(hex.isEmpty ? "none" : hex). Directory is in the paired BIX.",
                        isValid: nil,
                        bix: nil))
                }
            } catch {
                probes.append(GameDataHeaderProbe(
                    relativePath: file.relativePath,
                    detail: "Archive metadata could not be read: \(error.localizedDescription)",
                    isValid: false,
                    bix: nil))
            }
        }
        // Global diffuse resolution: a mesh may reference a texture that
        // was loaded from a different entry or archive than the mesh.
        var textureIndexByResourceId: [UInt32: Int] = [:]
        for (index, texture) in previews.enumerated() where texture.resourceId != 0 {
            if textureIndexByResourceId[texture.resourceId] == nil {
                textureIndexByResourceId[texture.resourceId] = index
            }
        }
        for index in stats.realMeshes.indices {
            let diffuseId = stats.realMeshes[index].diffuseTextureId
            if diffuseId != 0, let global = textureIndexByResourceId[diffuseId] {
                stats.realMeshes[index].textureIndex = global
            } else if diffuseId != 0 {
                // Pool churn replaced the texture at the old
                // index; a stale index paints a foreign (beige
                // plaster) texture on floors/walls (2.7 audit).
                stats.realMeshes[index].textureIndex = -1
            }
        }
        // Keep the most useful meshes: diffuse-mapped first, then named
        // building/vehicle/character meshes, then largest.
        let sceneRefIds = Set(stats.scenes.flatMap { $0.refs.map { $0.modelId } })
        func meshRank(_ mesh: RealMesh) -> Int {
            var rank = mesh.textureIndex >= 0 ? 10000 : 0
            if sceneRefIds.contains(mesh.resourceId) ||
                mesh.name.uppercased().contains("NIGHTMARKET") {
                rank += 1_000_000
            }
            let name = mesh.name.uppercased()
            for token in ["BLD", "STRFRNTS", "ALLEY", "PICKUP", "LIMO", "BODY", "SKIN", "VEHICLE", "ULTRALOWPED", "SIGN", "ROAD", "NIGHTMARKET", "WHEEL", "MINIMAP"] {
                if name.contains(token) { rank += 1000 }
            }
            // Wei Shen / player character meshes must survive the cap.
            for token in ["WEI", "SHEN", "PLAYER", "HERO", "SKIN_BODY", "SKIN_HEAD", "SKIN_BOBY", "WEI_HEAD", "WEI_HAIR", "WEI_ARMS", "T_TSHIRT", "P_JEANSBOOT", "S_WHITETOPS", "AM_020", "AM_B_014", "AM_012"] {
                if name.contains(token) { rank += 5000 }
            }
            // Skinned character parts (NPC body/head/arms) must
            // survive the 3000-mesh cap; dropping one submesh is a
            // headless/armless NPC (2.3.0).
            if !mesh.skinData.isEmpty { rank += 20000 }
            if mesh.archivePath.lowercased().contains("characters") { rank += 2000 }
            return rank + mesh.indices.count
        }
        stats.realMeshes = Array(stats.realMeshes.sorted {
            meshRank($0) > meshRank($1)
        }.prefix(3000))
        stats.meshDescriptions = stats.realMeshes.map {
            "\($0.archivePath)#\($0.entryIndex) name=\($0.name.isEmpty ? "-" : $0.name) material=\($0.materialId) diffuse=\($0.diffuseTextureId) textureIndex=\($0.textureIndex) vertices=\($0.vertexCount) indices=\($0.indices.count) bounds=\($0.boundsMin)..\($0.boundsMax)"
        }
        return (probes, previews, stats)
    }

    nonisolated private static func parseBix(
        rootURL: URL,
        file: GameDataFileItem,
        pairedBig: GameDataFileItem?,
        handle: FileHandle,
        textureBudget: Int,
        progress: @escaping @Sendable (Double, String) -> Void = { _, _ in }) throws
        -> (probe: GameDataHeaderProbe, previews: [RealTexturePreview],
            stats: AssetExtractionStats)
    {
        let header = try handle.read(upToCount: 144) ?? Data()
        func failure(_ message: String, diagnostic: BixDiagnostic? = nil)
            -> (probe: GameDataHeaderProbe, previews: [RealTexturePreview],
                stats: AssetExtractionStats)
        {
            (GameDataHeaderProbe(
                relativePath: file.relativePath,
                detail: message,
                isValid: false,
                bix: diagnostic), [], AssetExtractionStats())
        }

        guard header.count >= 144 else {
            return failure("BIX sample is smaller than the verified 144-byte header.")
        }
        let headerBytes = [UInt8](header)
        guard Array(headerBytes[0..<4]) == [168, 64, 92, 44] else {
            return failure("BIX magic does not match the verified value.")
        }

        func read32(_ bytes: [UInt8], _ offset: Int) -> UInt32 {
            UInt32(bytes[offset]) |
                (UInt32(bytes[offset + 1]) << 8) |
                (UInt32(bytes[offset + 2]) << 16) |
                (UInt32(bytes[offset + 3]) << 24)
        }

        // Verified against Burhan's real UI.bix: 144-byte header,
        // entry count at 88, entries-offset value 52 at 92 (relative to
        // the field position, so entries start at 92 + 52 = 144),
        // archive name at 112 (32 bytes), debug name at 44. Both length
        // fields store fileSize - 16.
        let declaredLengthMinus16 = read32(headerBytes, 4)
        let repeatedLength = read32(headerBytes, 8)
        let entryCount = read32(headerBytes, 88)
        let entriesOffsetRaw = read32(headerBytes, 92)
        let directoryOffset = UInt64(92) + UInt64(entriesOffsetRaw)
        let directoryBytes = UInt64(entryCount) * 24
        let minimumSize = Int64(clamping: directoryOffset + directoryBytes)
        func readName(_ offset: Int) -> String {
            let bytes = headerBytes[offset..<(offset + 32)].prefix { $0 != 0 }
            return String(bytes: Array(bytes), encoding: .ascii) ?? ""
        }
        let debugName = readName(44)
        let primaryArchiveName = readName(112)
        let archiveName = primaryArchiveName.isEmpty ? debugName : primaryArchiveName

        func diagnostic(
            parsedEntryCount: Int = 0,
            firstEntries: [BixEntryDiagnostic] = [],
            entriesOutsideBig: Int = 0,
            duplicateHashEntries: Int = 0,
            zeroCompressed: Int = 0,
            zeroDecompressed: Int = 0,
            assetSamples: [AssetSampleDiagnostic] = [],
            warnings: [String] = [],
            error: String? = nil) -> BixDiagnostic
        {
            BixDiagnostic(
                archiveName: archiveName,
                debugName: debugName,
                entriesOffsetRaw: entriesOffsetRaw,
                directoryOffset: directoryOffset,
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
                assetSamples: assetSamples,
                warnings: warnings,
                error: error)
        }

        if declaredLengthMinus16 != repeatedLength {
            let message = "BIX length fields differ."
            return failure(message, diagnostic: diagnostic(error: message))
        }
        if file.sizeBytes < 16 || Int64(declaredLengthMinus16) != file.sizeBytes - 16 {
            let message = "Declared BIX length does not match the actual file size."
            return failure(message, diagnostic: diagnostic(error: message))
        }
        if directoryOffset != 144 {
            let message = "Unsupported BIX entries offset \(entriesOffsetRaw); expected the verified 144-byte header layout."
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
            warnings.append("Trailing bytes after the directory; meaning unknown.")
        }
        if pairedBig == nil {
            warnings.append("No paired BIG file was found, so payload ranges could not be checked.")
        }

        var firstEntries: [BixEntryDiagnostic] = []
        var sampleCandidates: [BixEntryDiagnostic] = []
        var seenHashes = Set<UInt32>()
        var entriesOutsideBig = 0
        var duplicateHashEntries = 0
        var zeroCompressed = 0
        var zeroDecompressed = 0

        for index in 0..<parsedEntryCount {
            let offset = index * 24
            let rawWords = (0..<6).map { read32(directoryBytesRead, offset + $0 * 4) }
            let payloadOffsetBytes = UInt64(rawWords[1]) * 4
            // Gibbed BigFileSize layout: word 2 = loadOffset,
            // word 3 = compressedSize, word 4 = compressedExtra.
            let compressedLengthBytes = UInt64(rawWords[3])
            // Nominal stored region is compressed+extra at the payload
            // offset. A variable prefix precedes the QCMP magic inside
            // it, so the prefix length is unknown until sampling;
            // loadOffset is only the logical perm/temp split inside the
            // decompressed buffer, never a stored prefix length.
            let prefixLengthBytes: UInt64 = 0
            let qcmpOffsetBytes = payloadOffsetBytes
            let qcmpLengthBytes = compressedLengthBytes > 0
                ? compressedLengthBytes + UInt64(rawWords[4]) : 0
            let storedLengthBytes = compressedLengthBytes > 0
                ? qcmpLengthBytes : UInt64(rawWords[5])
            let withinBig: Bool?
            if let pairedBig {
                let bigSize = UInt64(max(pairedBig.sizeBytes, 0))
                let isWithin = payloadOffsetBytes <= bigSize &&
                    storedLengthBytes <= bigSize - payloadOffsetBytes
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
            let entryDiagnostic = BixEntryDiagnostic(
                index: index,
                rawWords: rawWords,
                hashHex: String(format: "0x%08X", rawWords[0]),
                payloadOffsetWords: rawWords[1],
                payloadOffsetBytes: payloadOffsetBytes,
                loadOffset: rawWords[2],
                compressedLength: rawWords[3],
                compressedLengthBytes: compressedLengthBytes,
                compressedExtra: rawWords[4],
                decompressedLength: rawWords[5],
                prefixLengthBytes: prefixLengthBytes,
                qcmpOffsetBytes: qcmpOffsetBytes,
                qcmpLengthBytes: qcmpLengthBytes,
                storedLengthBytes: storedLengthBytes,
                payloadRangeWithinBig: withinBig)
            if firstEntries.count < 8 {
                firstEntries.append(entryDiagnostic)
            }
            sampleCandidates.append(entryDiagnostic)
        }

        if entriesOutsideBig > 0 {
            warnings.append("Some stored payload ranges (compressed+extra at the payload offset) fall outside the paired BIG.")
        }
        if duplicateHashEntries > 0 {
            warnings.append("Duplicate BIX hash values were found.")
        }

        let sampled = sampleAssets(
            rootURL: rootURL,
            bixFile: file,
            pairedBig: pairedBig,
            candidates: sampleCandidates,
            textureBudget: textureBudget,
            progress: progress)
        let assetSamples = sampled.samples
        let recognizedSamples = assetSamples.filter {
            $0.decompressionSucceeded && $0.recognizedType != "Unknown"
        }.count
        let resultDiagnostic = diagnostic(
            parsedEntryCount: parsedEntryCount,
            firstEntries: firstEntries,
            entriesOutsideBig: entriesOutsideBig,
            duplicateHashEntries: duplicateHashEntries,
            zeroCompressed: zeroCompressed,
            zeroDecompressed: zeroDecompressed,
            assetSamples: assetSamples,
            warnings: warnings)
        return (GameDataHeaderProbe(
            relativePath: file.relativePath,
            detail: "Valid BIX directory · \(entryCount) declared · \(parsedEntryCount) parsed" +
                (archiveName.isEmpty ? "" : " · archive name: \(archiveName)") +
                " · \(assetSamples.count) asset samples, \(recognizedSamples) recognized" +
                (sampled.previews.isEmpty ? "" :
                    " · \(sampled.previews.count) real textures found"),
            isValid: true,
            bix: resultDiagnostic), sampled.previews, sampled.stats)
    }

    /// Decodes bounded entries from a paired BIG archive and extracts real
    /// perm/temp assets. Verified layout (Burhan's Global/SeekFreeBoot):
    /// perm and temp are SEPARATE BIX entries; the whole decompressed
    /// perm entry is perm data, the temp entry starts with a 16-byte
    /// 0x5E73CDD7 header, and a perm entry pairs with the temp entry
    /// whose decompressed size equals max(vn[12]+vn[13]) over its
    /// texture descriptors. QCMP magic search window is
    /// max(compressed+extra, loadOffset+64) bytes from the entry offset.
    nonisolated private static func sampleAssets(
        rootURL: URL,
        bixFile: GameDataFileItem,
        pairedBig: GameDataFileItem?,
        candidates: [BixEntryDiagnostic],
        textureBudget: Int,
        progress: @escaping @Sendable (Double, String) -> Void = { _, _ in })
        -> (samples: [AssetSampleDiagnostic], previews: [RealTexturePreview],
            stats: AssetExtractionStats)
    {
        let archiveName = (bixFile.relativePath as NSString)
            .lastPathComponent.lowercased()
        let isUiArchive = archiveName == "ui.bix"
        let maxSamples = isUiArchive ? 8 : 4
        let extractionArchives: Set<String> = [
            "characters.bix", "game.bix", "vehicles.bix",
            "charactershd.bix", "global.bix", "seekfreeboot.bix",
            "ui.bix", "animation.bix", "animationnis.bix"]
        let wantsExtraction = textureBudget > 0 &&
            extractionArchives.contains(archiveName)

        func makeSample(
            entry: BixEntryDiagnostic,
            prefixLengthBytes: UInt64 = 0,
            qcmpOffsetBytes: UInt64? = nil,
            qcmpLengthBytes: UInt64? = nil,
            qcmpReadLengthBytes: UInt64? = nil,
            storedLengthBytes: UInt64? = nil,
            decompressedOutputLength: Int? = nil,
            prefixType: String = "Unknown",
            prefixFirstBytesHex: String = "none",
            prefixChunk: ChunkHeaderDiagnostic? = nil,
            isQcmp: Bool = false,
            qcmpMode: String = "none",
            consumedCompressedBytes: Int? = nil,
            qcmpMagicOffsetInEntry: Int? = nil,
            qcmpEndian: String? = nil,
            headerCompressed: Int64? = nil,
            headerUncompressed: Int64? = nil,
            succeeded: Bool = false,
            recognizedType: String = "Unknown",
            chunk: ChunkHeaderDiagnostic? = nil,
            chunkTreeSummary: String? = nil,
            firstBytesHex: String = "none",
            error: String? = nil) -> AssetSampleDiagnostic
        {
            AssetSampleDiagnostic(
                archivePath: pairedBig?.relativePath ?? bixFile.relativePath,
                entryIndex: entry.index,
                hashHex: entry.hashHex,
                payloadOffsetBytes: entry.payloadOffsetBytes,
                loadOffset: entry.loadOffset,
                prefixLengthBytes: prefixLengthBytes,
                prefixType: prefixType,
                prefixFirstBytesHex: prefixFirstBytesHex,
                prefixChunk: prefixChunk,
                qcmpOffsetBytes: qcmpOffsetBytes ?? entry.qcmpOffsetBytes,
                qcmpLengthBytes: qcmpLengthBytes ?? entry.qcmpLengthBytes,
                qcmpReadLengthBytes: qcmpReadLengthBytes ?? entry.qcmpLengthBytes,
                storedLengthBytes: storedLengthBytes ?? entry.storedLengthBytes,
                compressedLengthBytes: entry.compressedLengthBytes,
                compressedExtra: entry.compressedExtra,
                decompressedLength: entry.decompressedLength,
                decompressedOutputLength: decompressedOutputLength,
                isQcmp: isQcmp,
                qcmpMode: qcmpMode,
                expectedTempLength: nil,
                consumedCompressedBytes: consumedCompressedBytes,
                qcmpMagicOffsetInEntry: qcmpMagicOffsetInEntry,
                qcmpEndian: qcmpEndian,
                qcmpHeaderCompressedSize: headerCompressed,
                qcmpHeaderUncompressedSize: headerUncompressed,
                decompressionSucceeded: succeeded,
                recognizedType: recognizedType,
                dds: nil,
                embeddedImage: nil,
                chunk: chunk,
                chunkTreeSummary: chunkTreeSummary,
                firstBytesHex: firstBytesHex,
                error: error)
        }

        guard let pairedBig else {
            return (candidates.first.map {
                [makeSample(entry: $0, error: "No paired BIG file; payload cannot be sampled.")]
            } ?? [], [], AssetExtractionStats())
        }
        let bigSize = UInt64(max(pairedBig.sizeBytes, 0))
        let bigURL = rootURL.appendingPathComponent(pairedBig.relativePath)
        let handle: FileHandle
        do {
            handle = try FileHandle(forReadingFrom: bigURL)
        } catch {
            return ([], [], AssetExtractionStats())
        }
        defer { try? handle.close() }

        func readRegion(offset: UInt64, length: UInt64) -> Data {
            guard offset < bigSize, length > 0 else { return Data() }
            let capped = min(length, bigSize - offset)
            do {
                try handle.seek(toOffset: offset)
                return try handle.read(upToCount: Int(capped)) ?? Data()
            } catch {
                return Data()
            }
        }

        struct DecodedEntry {
            var payload: Data
            var magicOffset: Int?
            var consumed: Int?
            var endian: String?
            var headerCompressed: Int64?
            var headerUncompressed: Int64?
            var mode: String
            var prefix: Data
            var readBytes: UInt64
            var error: String?
        }

        // One entry -> decompressed payload (whole perm or whole temp).
        func decodeEntry(_ entry: BixEntryDiagnostic) -> DecodedEntry {
            if entry.compressedLengthBytes == 0 {
                let payload = readRegion(
                    offset: entry.payloadOffsetBytes,
                    length: UInt64(entry.decompressedLength))
                return DecodedEntry(
                    payload: payload, magicOffset: nil, consumed: nil,
                    endian: nil, headerCompressed: nil,
                    headerUncompressed: nil, mode: "raw-entry",
                    prefix: Data(), readBytes: UInt64(payload.count),
                    error: payload.count == Int(entry.decompressedLength)
                        ? nil : "Short raw read \(payload.count)/\(entry.decompressedLength).")
            }
            // Magic search window: max(compressed+extra, loadOffset+64).
            let window = max(entry.qcmpLengthBytes,
                             UInt64(entry.loadOffset) + 64)
            let region = readRegion(offset: entry.payloadOffsetBytes,
                                    length: min(window, 16_777_216))
            // Optimized substring search: the catalog pass decodes
            // every Game.big entry, a byte loop over gigabytes of
            // search windows would dominate the first scan.
            var magicOffsets: [Int] = []
            for magic in [Data([0x51, 0x43, 0x4D, 0x50]),
                          Data([0x50, 0x4D, 0x43, 0x51])] {
                var searchStart = region.startIndex
                while magicOffsets.count < 64,
                      let found = region.range(
                        of: magic,
                        in: searchStart..<region.endIndex) {
                    magicOffsets.append(
                        region.distance(from: region.startIndex,
                                        to: found.lowerBound))
                    searchStart = region.index(after: found.lowerBound)
                }
            }
            magicOffsets.sort()
            var lastError = "No QCMP magic in search window \(region.count) bytes."
            for magicOffset in magicOffsets {
                let qcmpOffset = entry.payloadOffsetBytes + UInt64(magicOffset)
                let qcmpData = readRegion(offset: qcmpOffset,
                                          length: entry.qcmpLengthBytes)
                var output = Data(count: Int(entry.decompressedLength))
                var outputSize = 0
                var uncompressedHash: UInt64 = 0
                var compressed: Int64 = 0
                var uncompressed: Int64 = 0
                var isBigEndian: Int32 = 0
                var consumed = 0
                var errorBuffer = [CChar](repeating: 0, count: 256)
                let status = qcmpData.withUnsafeBytes { inputBuffer in
                    output.withUnsafeMutableBytes { outputBuffer in
                        sdieQcmpDecompress(
                            inputBuffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                            inputBuffer.count,
                            outputBuffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                            outputBuffer.count,
                            &outputSize, &uncompressedHash,
                            &compressed, &uncompressed, &isBigEndian,
                            &consumed, &errorBuffer, errorBuffer.count)
                    }
                }
                if status != 0 && outputSize == Int(entry.decompressedLength) {
                    return DecodedEntry(
                        payload: output, magicOffset: magicOffset,
                        consumed: consumed,
                        endian: isBigEndian != 0 ? "big" : "little",
                        headerCompressed: compressed,
                        headerUncompressed: uncompressed,
                        mode: "header-at-entry+\(magicOffset)",
                        prefix: region.prefix(magicOffset),
                        readBytes: UInt64(region.count) + UInt64(qcmpData.count),
                        error: nil)
                }
                let message = String(cString: errorBuffer)
                if !message.isEmpty { lastError = message }
            }
            return DecodedEntry(
                payload: Data(), magicOffset: magicOffsets.first,
                consumed: nil, endian: nil, headerCompressed: nil,
                headerUncompressed: nil, mode: "failed",
                prefix: Data(), readBytes: UInt64(region.count),
                error: lastError)
        }

        func isTempPayload(_ data: Data) -> Bool {
            data.count >= 16 &&
                data[0] == 0xD7 && data[1] == 0xCD &&
                data[2] == 0x73 && data[3] == 0x5E
        }

        var samples: [AssetSampleDiagnostic] = []
        var previews: [RealTexturePreview] = []
        var stats = AssetExtractionStats()
        // Night Market scene refs, filled when entry 1496 is decoded;
        // later entries keep only meshes the scene actually places.
        var sceneRefIds = Set<UInt32>()
        // 1.8.0 city streaming: district anchor scenes (Night
        // Market 1496, North Point CELL_276 1190, Central/Soho
        // CELL_85 519, Kennedy Town CELL_25 4317, Aberdeen
        // CELL_211 5176, Ferry CELL_394 63, Victoria Park CELL_15
        // 514) plus the entries their refs resolve to, verified
        // offline against the full Game.big scene catalog
        // (970 scenes; shared targets 1388/1164/1471/1515/3667
        // carry most instances in every district).
        let sceneTargetEntries: Set<Int> = [
            1496, 1190, 519, 4317, 5176, 63, 514, 2033,
            1388, 1164, 389, 448, 620, 1471, 1515, 236, 3667, 255,
            972, 278, 238, 3329, 1429, 106, 312, 277, 474, 1075,
            691, 1171, 516, 563, 910, 515]

        // Diagnostic samples: first entries, smallest, then in order.
        let diagnosticEligible = candidates.filter { entry in
            entry.payloadOffsetBytes < bigSize &&
                entry.decompressedLength >= 16 &&
                entry.decompressedLength <= 4_194_304 &&
                entry.qcmpLengthBytes <= 4_194_304
        }
        var diagnosticSelected: [BixEntryDiagnostic] = []
        var diagnosticIndexes = Set<Int>()
        func addDiagnostic(_ entry: BixEntryDiagnostic) {
            if diagnosticSelected.count < maxSamples &&
                diagnosticIndexes.insert(entry.index).inserted {
                diagnosticSelected.append(entry)
            }
        }
        for entry in diagnosticEligible.prefix(2) { addDiagnostic(entry) }
        for entry in diagnosticEligible.sorted(by: {
            $0.decompressedLength != $1.decompressedLength
                ? $0.decompressedLength < $1.decompressedLength
                : $0.index < $1.index
        }) { addDiagnostic(entry) }
        for entry in diagnosticEligible { addDiagnostic(entry) }

        // Extraction candidates: larger packs first (city/character/
        // vehicle texture packs and mesh packs), bounded sizes.
        let perArchiveTextureCap: Int = {
            switch archiveName {
            case "game.bix": return 384
            case "characters.bix": return 128
            case "global.bix": return 12
            case "vehicles.bix": return 24
            case "charactershd.bix": return 8
            case "seekfreeboot.bix": return 12
            case "ui.bix": return 24
            default: return 0
            }
        }()
        let textureCap = min(textureBudget, perArchiveTextureCap)
        // Known-good entries from the offline inventory of Burhan's
        // exact archives come first, so Wei Shen, the night-market
        // street, building fronts, a vehicle and the minimap are
        // extracted before the bounded largest-first sweep. Entry
        // indexes are only a priority hint; every entry is still
        // decoded and validated from the user's own files.
        let priorityEntries: [Int]
        switch archiveName {
        // 1.5.0: mesh entries interleaved with the perm entries that
        // actually contain their diffuse textures (offline-verified
        // against Burhan's archives): WEI_HEAD_D 3552442394 in
        // Characters#898, TF_B_024_D 861994884 in #809,
        // TS_B_SEXYGIRL03_D 523702362 in #1834, 18K body
        // 1818833609 in #3329, streetworker 4274206409 in #3210,
        // TIFFANYDATE_D 3786674534 in #3921, TIFFANY_D 3065674975
        // in #2400; Game: alley/storefront diffuse in #1388
        // (681277261/1916512424/2144146800), SRF_ALLEYGREYWALL001_S
        // 1050871628 in #269, SRF_PLASTER001_S 3377729059 in #96,
        // SRF_BRICKWALLOLD001_S 1973013390 in #519, big alley
        // buildings #389/#448; Vehicles wheel 1224697959 in #616;
        // Global DEFAULTBLACK 840494775 in #809.
        // 876 = skeleton rigs (BasicMale) for Havok animation (1.7.0).
        // 1.9.0 Wei outfit (offline-verified): T_TSHIRT mesh 1678 +
        // variant textures 2276, P_JEANSBOOT 188 + 853, S_WHITETOPS
        // 3945 + 3216; NPC bodies AM_020 27 + head 2863, AM_B_014
        // 131, AM_012 165.
        case "characters.bix": priorityEntries = [2907, 898, 1678, 2276, 188, 853, 3945, 3216, 876, 681, 70,
            // NPC variety (2.2.0, offline-verified body/head/texture
            // perms): diffuse perms MUST be here or NPCs render
            // with Wei fallback textures and no heads.
            27, 842, 2863, 2159, 165, 932, 2900, 2219, 131, 903,
            163, 933, 2692, 2000, 195, 960, 2727, 2024,
            1769, 1040, 3366, 3661, 0, 809, 2829, 2126,
            3, 810, 2826, 2124, 189, 966, 2732, 2021,
            92, 865, 2868, 2185, 9, 3210, 2638, 2414,
            3902, 1228, 1360, 1570, 2160, 3949, 2729, 2027,
            2572, 3850, 3107, 3871, 2481, 3730, 2540, 2289,
            1751, 1602, 651, 376, 3164, 1784, 1018, 268,
            1653, 2808, 2902, 2220, 1378,
            2, 1834, 8, 3329, 1373, 3921, 3950, 2400]
        // 664 = locomotion set, 819 = Wei combat combos (1.7.0).
        // 716 = PED_Walk_CYC_2, 5 = PED_Idle_HandsInPockets (NPCs).
        case "animation.bix": priorityEntries = [664, 819, 962, 750, 243, 54, 716, 5, 253, 727, 78, 320, 628, 240]
        // 1.6.0 Night Market slice: scene entry 1496 (NP_NIGHTMARKET_04,
        // 344 refs / 2508 instances) and geo entry 2033 first, then the
        // entries its refs resolve to (offline-verified: 1388=129 refs,
        // 1164=52, 389=41, 448=7, 620, 1471, 1515, ...), then the
        // 1.5.0 street entries. Indexes are a priority hint only.
        case "game.bix": priorityEntries = [1496, 569, 1190, 519, 4317, 5176, 63, 514, 2033, 1388, 1164, 389, 448, 620, 1471, 1515, 236, 3667, 255, 972, 278, 238, 3329, 1429, 106, 312, 277, 474, 1075, 691, 1171, 516, 563, 910, 515, 269, 372, 96]
        // Teil A (offline-verified): 434 = LIMO01 body, 631 =
        // shared V_PAINT01_D/V_GLASS01_D/V_ENGINE01_D, 510 =
        // V_LIMO01_MISC01_D + glass, 143 = CUNGSAU02 body,
        // 318 = CUNGSAU misc/glass/engine, 9 = WHEELSTYLE05
        // mesh, 616 = its texture. Without 434/631 the car had
        // no paint/glass diffuse at all (blue/grey block).
        case "vehicles.bix": priorityEntries = [434, 631, 510, 143, 318, 9, 616, 6, 8, 18]
        // 526 = HUD core (minimap ring/meter/region), 1866 = HD
        // icons, 980 = Night Market minimap tile seed. 2.3 UI
        // (offline-verified): 265 = SD_LOGO (DXT5; entry 157 is a
        // format-0 noise decode, priority order makes 265 win) +
        // CCHAR_MAINMENU + BACKING_9SLICE slots, 109 =
        // LOADING_BACKGROUND_01, 704 = CCHAR_PAUSED, 1028 =
        // ICON_LOADING, 52 = ICON_PAUSE_*, 351 =
        // PAUSE_LOGO_POLICE_BLUR, 443 = BACKING_9SLICE_LARGE.
        // GFx movies (offline-verified entries): 657 Hud,
        // 1932 MainMenu, 2053 PauseMenu, 1368 MinimapIcons,
        // 491 WorldMap, 909 Loading, 1986 GfxFontLib, plus
        // imported movies 979 RaceHud, 1509 CombatMeter,
        // 484 Buff, 1563 RadioStations, 739 GameplayHelp,
        // 436 FullscreenFX, 1398 AccordionMenu.
        case "ui.bix": priorityEntries = [526, 1866, 265, 109, 704, 1028, 52, 351, 443, 1325, 1402, 2063, 1994, 372, 463, 54, 980,
            657, 1932, 2053, 1368, 491, 909, 1986, 979, 1509, 484, 1563, 739, 436, 1398]
        case "animationnis.bix": priorityEntries = [13]
        case "global.bix": priorityEntries = [421, 343, 352, 809]
        // 12 = LIMO01 body, 14 = WHEELSTYLE12 wheel mesh,
        // 15 = limo misc/glass textures, 28 = wheel texture.
        case "seekfreeboot.bix": priorityEntries = [12, 14, 15, 28, 25]
        default: priorityEntries = []
        }
        let priorityRank = Dictionary(
            uniqueKeysWithValues: priorityEntries.enumerated().map {
                ($0.element, $0.offset)
            })
        let extractionCandidates: [BixEntryDiagnostic] = wantsExtraction
            ? candidates.filter { entry in
                entry.payloadOffsetBytes < bigSize &&
                    entry.decompressedLength >= 512 &&
                    entry.decompressedLength <= 16_777_216 &&
                    entry.qcmpLengthBytes <= 16_777_216
              }.sorted {
                let left = priorityRank[$0.index] ?? Int.max
                let right = priorityRank[$1.index] ?? Int.max
                if left != right { return left < right }
                return $0.decompressedLength != $1.decompressedLength
                    ? $0.decompressedLength > $1.decompressedLength
                    : $0.index < $1.index
              }
            : []
        // Temp pairing index: decompressed size -> entries.
        var entriesByDecompressedSize: [UInt32: [BixEntryDiagnostic]] = [:]
        var entriesByHash: [UInt32: BixEntryDiagnostic] = [:]
        for entry in candidates {
            entriesByDecompressedSize[entry.decompressedLength, default: []]
                .append(entry)
            if let hash = entry.rawWords.first {
                entriesByHash[hash] = entry
            }
        }

        // Hard budgets keep the scan fast and the UI responsive; direct
        // BC decoding needs no hypothesis search any more.
        let maxAttempts = archiveName == "animation.bix" ? 12
            : archiveName == "animationnis.bix" ? 2
            : archiveName == "seekfreeboot.bix" ? 30
            : archiveName == "game.bix" ? 96
            : archiveName == "characters.bix" ? 96 : 48
        let maxReadBytes: UInt64 = 536_870_912
        var attempts = 0
        var readBytes: UInt64 = 0
        var tempCache: [Int: Data] = [:]
        var tempCacheBytes = 0
        var processedIndexes = Set<Int>()

        func processEntry(_ entry: BixEntryDiagnostic, isDiagnostic: Bool) {
            if processedIndexes.contains(entry.index) { return }
            processedIndexes.insert(entry.index)
            let decoded = decodeEntry(entry)
            readBytes += decoded.readBytes
            if entry.compressedLengthBytes > 0 && decoded.error == nil {
                stats.qcmpSuccesses += 1
            }
            if isDiagnostic {
                let classification = classifyPayload(decoded.payload)
                let chunkAnalysis = analyzeChunks(decoded.payload)
                samples.append(makeSample(
                    entry: entry,
                    prefixLengthBytes: UInt64(decoded.magicOffset ?? 0),
                    qcmpOffsetBytes: entry.payloadOffsetBytes +
                        UInt64(decoded.magicOffset ?? 0),
                    qcmpReadLengthBytes: decoded.readBytes,
                    decompressedOutputLength: decoded.error == nil
                        ? decoded.payload.count : nil,
                    prefixType: classifyPayload(decoded.prefix).type,
                    prefixFirstBytesHex: hexPrefix(decoded.prefix),
                    prefixChunk: chunkHeader(decoded.prefix),
                    isQcmp: decoded.magicOffset != nil,
                    qcmpMode: decoded.mode,
                    consumedCompressedBytes: decoded.consumed,
                    qcmpMagicOffsetInEntry: decoded.magicOffset,
                    qcmpEndian: decoded.endian,
                    headerCompressed: decoded.headerCompressed,
                    headerUncompressed: decoded.headerUncompressed,
                    succeeded: decoded.error == nil,
                    recognizedType: classification.type,
                    chunk: chunkHeader(decoded.payload),
                    chunkTreeSummary: chunkAnalysis.summary,
                    firstBytesHex: hexPrefix(decoded.payload),
                    error: decoded.error))
            }
            guard wantsExtraction, decoded.error == nil,
                  !decoded.payload.isEmpty,
                  !isTempPayload(decoded.payload) else { return }

            // City catalog (1.9.0): metadata for every Game.big perm
            // entry decoded during extraction; the full pass below
            // covers the rest.
            if archiveName == "game.bix" {
                Self.accumulateCatalog(
                    perm: decoded.payload, entryIndex: entry.index,
                    into: &stats.cityCatalog)
            }
            if archiveName == "ui.bix" {
                var scratch = CityCatalogData()
                for (_, name) in Self.accumulateCatalog(
                    perm: decoded.payload, entryIndex: entry.index,
                    into: &scratch)
                where name.hasPrefix("MMAP_") ||
                    name.hasPrefix("HUD_") ||
                    name.hasPrefix("ICON_") ||
                    name.hasPrefix("LOADING_") ||
                    name.hasPrefix("SD_LOGO") ||
                    name.hasPrefix("BACKING_") ||
                    name.hasPrefix("CCHAR_") ||
                    name.hasPrefix("FX_") ||
                    name.hasPrefix("PAUSE_") ||
                    name.hasPrefix("COPRADIUS") ||
                    name.hasPrefix("STICK_") {
                    if stats.uiTextureEntryByName[name] == nil {
                        stats.uiTextureEntryByName[name] = entry.index
                    }
                }
            }

            // Havok animation chunks (1.7.0): keep only the BasicMale
            // skeleton and Wei's locomotion/jab clips, whole-chunk.
            if archiveName == "characters.bix" && entry.index == 876 &&
                (stats.skeletonChunk == nil ||
                 stats.femaleSkeletonChunk == nil) {
                let rigs = Self.extractNamedChunks(
                    payload: decoded.payload,
                    names: ["BasicMale", "BasicFemale"])
                if stats.skeletonChunk == nil {
                    stats.skeletonChunk = rigs["BasicMale"]
                }
                if stats.femaleSkeletonChunk == nil {
                    stats.femaleSkeletonChunk = rigs["BasicFemale"]
                }
            }
            if archiveName == "game.bix" && entry.index == 569 &&
                stats.roadChunk == nil {
                stats.roadChunk = Self.extractNamedChunks(
                    payload: decoded.payload,
                    names: ["RoadNetwork"])["RoadNetwork"]
            }
            if archiveName == "global.bix" && entry.index == 421 &&
                stats.vehicleDataPayload == nil {
                stats.vehicleDataPayload = decoded.payload
            }
            if archiveName == "ui.bix" &&
                [1325, 1402, 2063, 1994, 372].contains(entry.index) {
                let wanted: Set<String> = [
                    "german_GameplayAct1", "german_Gameplay",
                    "german_NIS", "german_Global", "german_Front-End"]
                for (name, data) in Self.extractNamedChunks(
                    payload: decoded.payload, names: wanted)
                where stats.localizedChunks[name] == nil {
                    stats.localizedChunks[name] = data
                }
            }
            if archiveName == "ui.bix" {
                // Original GFx movies, whole-chunk by name.
                // Entry indexes above are only a priority hint;
                // the chunk name inside the payload decides.
                let wanted: Set<String> = [
                    "Hud", "MainMenu", "PauseMenu", "MinimapIcons",
                    "WorldMap", "Loading", "GfxFontLib",
                    "RaceHud", "CombatMeter", "Buff",
                    "RadioStations", "GameplayHelp",
                    "FullscreenFX", "AccordionMenu"]
                for (name, data) in Self.extractNamedChunks(
                    payload: decoded.payload, names: wanted)
                where stats.gfxChunks[name] == nil {
                    stats.gfxChunks[name] = data
                }
            }
            if archiveName == "animationnis.bix" && entry.index == 13 {
                // First story mission NIS (2.1.0): Vendor
                // Extortion intro, Wei + Winston + camera clips.
                let wanted: Set<String> = [
                    "NIS_VENDOR_EXTORTION_INTRO_WEI",
                    "NIS_VENDOR_EXTORTION_INTRO_WINSTON",
                    "NIS_VENDOR_EXTORTION_INTRO_CAMERA"]
                for (clipName, clipData) in Self.extractNamedChunks(
                    payload: decoded.payload, names: wanted)
                where stats.animationChunks[clipName] == nil {
                    stats.animationChunks[clipName] = clipData
                }
            }
            if archiveName == "animation.bix" &&
                [664, 819, 962, 750, 243, 54, 716, 5, 253, 727, 78, 320, 628, 240].contains(entry.index) {
                let wanted: Set<String> = [
                    "LOC_Stand_Idle", "LOC_Walk_FRT_CYC", "LOC_Jog_CYC",
                    "LOC_Run_CYC", "STR_LCombo01_L_Jab_Hi",
                    "STR_LCombo02_R_Cross_Hi", "STR_LCombo03_L_Hook_Hi",
                    "STR_LCombo04_R_Overhand_Hi",
                    "STR_LCombo05_L_Uppercut_Hi",
                    "STR_HCombo01_SideKick_Mid", "STR_Idle_Ready",
                    "DEF_Block_HI_Center", "DEF_Block_HI_Center_INIT",
                    "DEF_Evade_Dodge", "DEF_Evade_Duck",
                    "PED_Walk_CYC_2", "PED_Walk_CYC_3",
                    "PED_Walk_Fast_CYC", "PED_Stand_Idle",
                    "PED_Idle_HandsInPockets", "PED_Idle_HandsBehindBack",
                    "PED_Stand_CrossArms", "PED_Stand_LookWatch",
                    "PED_Idle_Sit_01",
                    // Enemy combat (2.1.0): real thug attacks,
                    // hit reactions, KO and Wei counter clips.
                    "THG_STR_Punch_LFT_Hi_Light_Jab",
                    "THG_BRW_STR_LungePunch",
                    "THG_STR_Kick_LFT_MID_Heavy_Round",
                    "THG_BRW_Taunt_HandPunch",
                    "STR_Reac_Knockdown_Hi_RIT",
                    "BCK_Reac_Light",
                    "GRD_KO_LieBack_PosX",
                    "GRD_Reac_Getup_PosX_Back",
                    "DEF_Counter_High_Right_GIV",
                    "DEF_Counter_High_Right_Quick_RCV",
                    // Full original combat set (2.2.0): directional
                    // blocks, heavy chain, counters, grab, sway.
                    "STR_HCombo02_L_KneeKick_Mid",
                    "STR_HCombo02_L_RoundKick_Hi",
                    "STR_HCombo02_R_RoundKick_Low",
                    "STR_HCombo03_R_BackSpinKick_Hi",
                    "STR_LCombo04_BackHand",
                    "STR_LCombo05_BackSpinFist",
                    "DEF_Block_HI_LFT", "DEF_Block_HI_LFT_INIT",
                    "DEF_Block_HI_RIT", "DEF_Block_HI_RIT_INIT",
                    "DEF_Block_MID_Center", "DEF_Block_MID_Center_INIT",
                    "DEF_Block_MID_LFT", "DEF_Block_MID_LFT_INIT",
                    "DEF_Block_MID_RIT", "DEF_Block_MID_RIT_INIT",
                    "DEF_Block_LO_LFT", "DEF_Block_LO_LFT_INIT",
                    "DEF_Block_LO_RIT", "DEF_Block_LO_RIT_INIT",
                    "DEF_Block_Break_HI_STR", "DEF_Block_Break_MID_STR",
                    "DEF_Block_HI_STR_Shove", "DEF_Evade_SwayBack",
                    "DEF_Counter_High_Left_GIV",
                    "DEF_Counter_High_Left_Quick_GIV",
                    "DEF_Counter_Kick_Mid_Right_GIV",
                    "DEF_Counter_Kick_HI_RIT_GIV",
                    "DEF_Counter_Back_Punch_Mid_Left_GIV",
                    "GRA_Trans_Ready2IdleFront_Player_GI",
                    "GRA_Trans_Ready2IdleFront_Player_RC",
                    "GRA_Str_Punch_GIV", "GRA_Str_Punch_RCV",
                    "GRA_Takedown_FRT_GIV", "GRA_Takedown_FRT_RCV",
                    "DEF_Counter_High_Right_RCV",
                    "STR_Reac_LCombo01_Jab", "STR_Reac_LCombo02_Cross",
                    "STR_Reac_LCombo03_Hook", "STR_Reac_LCombo04_OverR",
                    "STR_Reac_LCombo05_Uppercut"]
                for (clipName, clipData) in Self.extractNamedChunks(
                    payload: decoded.payload, names: wanted)
                where stats.animationChunks[clipName] == nil {
                    stats.animationChunks[clipName] = clipData
                }
            }

            // Pair with the separate temp entry by required size.
            let required = decoded.payload.withUnsafeBytes { buffer in
                sdiePermTempRequiredSize(
                    buffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                    buffer.count)
            }
            var tempPayload = Data()
            var tempEntryIndex: Int?
            if required > 0,
               let partners = entriesByDecompressedSize[UInt32(clamping: required)] {
                // Exact pairing (verified 24.12.2026, 572/572 UI
                // pairs, Game 5298/5299): tempHash = permHash XOR
                // 0xEF5D0004. Size alone is ambiguous (all minimap
                // tiles share one temp size).
                let hashPartner = entry.rawWords.first.flatMap {
                    entriesByHash[$0 ^ 0xEF5D0004]
                }
                let orderedPartners = hashPartner.map { [$0] } ??
                    partners
                for partner in orderedPartners
                where partner.index != entry.index {
                    if let cached = tempCache[partner.index] {
                        tempPayload = cached
                        tempEntryIndex = partner.index
                        break
                    }
                    let partnerDecoded = decodeEntry(partner)
                    readBytes += partnerDecoded.readBytes
                    if partnerDecoded.error == nil &&
                        isTempPayload(partnerDecoded.payload) {
                        tempPayload = partnerDecoded.payload
                        tempEntryIndex = partner.index
                        if tempCacheBytes + tempPayload.count <= 67_108_864 {
                            tempCache[partner.index] = tempPayload
                            tempCacheBytes += tempPayload.count
                        }
                        break
                    }
                }
            }
            let bigLimits = archiveName == "game.bix" &&
                sceneTargetEntries.contains(entry.index)
            guard let extracted = parsePermTemp(
                perm: decoded.payload, temp: tempPayload,
                archivePath: pairedBig.relativePath, entry: entry,
                bigLimits: bigLimits)
            else { return }
            // 1.8.0: keep every extracted scene (district anchors
            // and neighbours), not only the Night Market; the
            // streaming planner activates cells around the player.
            for scene in extracted.scenes {
                if !stats.scenes.contains(where: {
                    $0.entryIndex == scene.entryIndex &&
                    $0.name == scene.name
                }) {
                    stats.scenes.append(scene)
                }
                sceneRefIds.formUnion(scene.refs.map { $0.modelId })
            }
            for mesh in extracted.meshes where mesh.resourceId != 0 {
                if stats.meshEntryByResourceId[String(mesh.resourceId)] == nil {
                    stats.meshEntryByResourceId[String(mesh.resourceId)] =
                        entry.index
                }
            }
            stats.textureDescriptors += extracted.descriptors
            stats.materialChunks += extracted.materials
            stats.streamChunks += extracted.streams
            stats.meshInfoChunks += extracted.meshInfos
            stats.skeletonChunks += extracted.skeletons
            stats.materialSlotDescriptions.append(
                contentsOf: extracted.materialSlots)
            if extracted.descriptors > 0 || extracted.meshInfos > 0 ||
                !extracted.meshes.isEmpty {
                stats.permTempSummaries.append(
                    "\(pairedBig.relativePath)#\(entry.index) \(entry.hashHex)" +
                    (tempEntryIndex.map { " +temp#\($0)" } ?? "") +
                    ": \(extracted.summary)")
            }
            // Keep diffuse-referenced and validated textures first.
            let referencedIds = Set(extracted.meshes.map { $0.diffuseTextureId })
                .union(stats.realMeshes.map { $0.diffuseTextureId })
            func diffuseNameScore(_ name: String) -> Int {
                let upper = name.uppercased()
                if upper.hasSuffix("_D") || upper.contains("_D_") ||
                    upper.hasSuffix("_D_HD") { return 2 }
                if upper.hasSuffix("_S") || upper.contains("_S_") { return 0 }
                if upper.hasSuffix("_N") || upper.contains("_N_") { return 1 }
                return 1
            }
            let rankedTextures = extracted.textures.sorted {
                let leftRef = referencedIds.contains($0.resourceId) ? 1 : 0
                let rightRef = referencedIds.contains($1.resourceId) ? 1 : 0
                if leftRef != rightRef { return leftRef > rightRef }
                let leftDiffuse = diffuseNameScore($0.name)
                let rightDiffuse = diffuseNameScore($1.name)
                if leftDiffuse != rightDiffuse { return leftDiffuse > rightDiffuse }
                if $0.validationScore != $1.validationScore {
                    return $0.validationScore > $1.validationScore
                }
                return $0.width * $0.height > $1.width * $1.height
            }
            for texture in rankedTextures
            where (texture.width >= 32 && texture.height >= 32 ||
                   // V_PAINT01_D is a 16x16 white paint swatch;
                   // dropping it left every car unpainted.
                   referencedIds.contains(texture.resourceId) &&
                   texture.width >= 16 && texture.height >= 16) &&
                // _S/_N maps are never displayed as diffuse and must
                // not consume the texture cap.
                diffuseNameScore(texture.name) > 0 &&
                !previews.contains(where: {
                    texture.resourceId != 0 &&
                    $0.resourceId == texture.resourceId
                }) {
                if previews.count < textureCap {
                    previews.append(texture)
                } else if referencedIds.contains(texture.resourceId),
                          let replaceIndex = previews.indices
                            .filter({ !referencedIds.contains(previews[$0].resourceId) })
                            .min(by: { previews[$0].validationScore <
                                       previews[$1].validationScore }) {
                    previews[replaceIndex] = texture
                } else {
                    continue
                }
                stats.loadedTextureDescriptions.append(
                    "\(texture.archivePath)#\(texture.entryIndex) id=\(texture.resourceId) \(texture.width)x\(texture.height) \(texture.format) name=\(texture.name) score=\(texture.validationScore) \(texture.interpretation)")
            }
            let meshCap = archiveName == "game.bix" && !sceneRefIds.isEmpty
                ? 2800 : archiveName == "characters.bix" ? 340 : 160
            if stats.realMeshes.count < meshCap {
                // With a scene loaded, target entries contribute only
                // meshes the scene places (plus the merged geo mesh);
                // other entries keep the ranked street/character set.
                let candidateMeshes = bigLimits && !sceneRefIds.isEmpty
                    ? extracted.meshes.filter {
                        sceneRefIds.contains($0.resourceId) ||
                        $0.name.uppercased().contains("NIGHTMARKET")
                      }
                    : extracted.meshes
                let rankedMeshes = candidateMeshes.sorted {
                    let left = ($0.textureIndex >= 0 ? 100000 : 0) +
                        $0.indices.count
                    let right = ($1.textureIndex >= 0 ? 100000 : 0) +
                        $1.indices.count
                    return left > right
                }
                for var mesh in rankedMeshes {
                    // Skinning data only for the player body/head;
                    // every character mesh carrying it would bloat
                    // the extraction cache.
                    let upperName = mesh.name.uppercased()
                    if !upperName.contains("WEI_HEAD") &&
                        !upperName.contains("SKIN_BODY") &&
                        !upperName.contains("SKIN_HEAD") &&
                        // AM_048 ships as SKIN_BOBY (original typo)
                        // and AS_MALEVENDOR as _BODY_A_MT00; both lost
                        // their skinning here (2.3.0).
                        !upperName.contains("SKIN_BOBY") &&
                        !upperName.contains("_A_MT00") &&
                        !upperName.contains("T_TSHIRT") &&
                        !upperName.contains("P_JEANSBOOT") &&
                        !upperName.contains("S_WHITETOPS") {
                        mesh.paletteBoneNames = []
                        mesh.skinData = Data()
                    }
                    if mesh.textureIndex >= 0 &&
                        mesh.textureIndex < extracted.textures.count {
                        let local = extracted.textures[mesh.textureIndex]
                        mesh.textureIndex = previews.firstIndex(where: {
                            local.resourceId != 0 &&
                            $0.resourceId == local.resourceId
                        }) ?? -1
                    }
                    stats.realMeshes.append(mesh)
                    if stats.realMeshes.count >= meshCap { break }
                }
            }
        }

        for entry in diagnosticSelected {
            if Task.isCancelled { break }
            processEntry(entry, isDiagnostic: true)
        }
        for entry in extractionCandidates {
            if Task.isCancelled { break }
            if attempts >= maxAttempts || readBytes > maxReadBytes { break }
            // Never stop before the priority entries are processed:
            // the old condition broke after Game entry 389 (attempt
            // 5), so ref-target entries 448+ were never decoded and
            // most scene diffuse textures were missing.
            let priorityDone = priorityEntries.allSatisfy {
                processedIndexes.contains($0)
            }
            if priorityDone && previews.count >= textureCap &&
                stats.realMeshes.count >= 64 &&
                stats.diffuseMapped >= 40 &&
                (archiveName != "game.bix" || stats.scenes.count >= 6) {
                break
            }
            // Characters: _S/_N filtering means the texture cap is
            // no longer reachable; stop shortly after the priority
            // entries instead of decoding 96 large entries.
            // Animation: only entries 664/819 matter (locomotion +
            // jab clips); never sweep the other 1017 entries.
            if priorityDone && (archiveName == "animation.bix" ||
                                archiveName == "animationnis.bix") {
                break
            }
            if priorityDone && archiveName == "characters.bix" &&
                attempts > priorityEntries.count + 12 &&
                stats.realMeshes.count >= 20 {
                break
            }
            if processedIndexes.contains(entry.index) { continue }
            attempts += 1
            processEntry(entry, isDiagnostic: false)
        }
        // Full city catalog pass (1.9.0): decode every remaining
        // Game.big entry once and keep only scene/mesh/texture
        // metadata. ~2.7 GB decompressed on the verified archive;
        // the result is cached, so this runs on the first scan only
        // and makes the whole city streamable on demand.
        if archiveName == "game.bix" && wantsExtraction {
            stats.cityCatalog.gameEntries = candidates
            stats.cityCatalog.gameBigRelativePath = pairedBig.relativePath
            let total = max(candidates.count, 1)
            var done = 0
            for entry in candidates {
                if Task.isCancelled { break }
                done += 1
                if done % 200 == 0 {
                    progress(0.30 + 0.45 * Double(done) / Double(total),
                             "Stadt-Katalog: Eintrag \(done)/\(total)…")
                }
                if processedIndexes.contains(entry.index) { continue }
                processedIndexes.insert(entry.index)
                let decoded = decodeEntry(entry)
                guard decoded.error == nil, !decoded.payload.isEmpty,
                      !isTempPayload(decoded.payload) else { continue }
                stats.qcmpSuccesses += entry.compressedLengthBytes > 0
                    ? 1 : 0
                Self.accumulateCatalog(
                    perm: decoded.payload, entryIndex: entry.index,
                    into: &stats.cityCatalog)
            }
            progress(0.78, "Stadt-Katalog fertig: " +
                     "\(stats.cityCatalog.scenes.count) Zellen")
        }
        // UI catalog pass (1.9.0): texture name -> entry for every
        // UI.big perm, so minimap tiles decode on demand by name.
        if archiveName == "ui.bix" && wantsExtraction {
            stats.uiEntries = candidates
            stats.uiBigRelativePath = pairedBig.relativePath
            var scratch = CityCatalogData()
            for entry in candidates {
                if Task.isCancelled { break }
                if processedIndexes.contains(entry.index) {
                    // Already extracted; names come from previews.
                    continue
                }
                processedIndexes.insert(entry.index)
                let decoded = decodeEntry(entry)
                guard decoded.error == nil, !decoded.payload.isEmpty,
                      !isTempPayload(decoded.payload) else { continue }
                for (_, name) in Self.accumulateCatalog(
                    perm: decoded.payload, entryIndex: entry.index,
                    into: &scratch)
                where name.hasPrefix("MMAP_") ||
                    name.hasPrefix("HUD_") ||
                    name.hasPrefix("ICON_") ||
                    name.hasPrefix("LOADING_") ||
                    name.hasPrefix("SD_LOGO") ||
                    name.hasPrefix("BACKING_") ||
                    name.hasPrefix("CCHAR_") ||
                    name.hasPrefix("FX_") ||
                    name.hasPrefix("PAUSE_") ||
                    name.hasPrefix("COPRADIUS") ||
                    name.hasPrefix("STICK_") {
                    if stats.uiTextureEntryByName[name] == nil {
                        stats.uiTextureEntryByName[name] = entry.index
                    }
                }
            }
            for texture in previews where !texture.name.isEmpty {
                if stats.uiTextureEntryByName[texture.name] == nil {
                    stats.uiTextureEntryByName[texture.name] =
                        texture.entryIndex
                }
            }
        }
        return (samples, previews, stats)
    }

    /// Parses the C++ catalog blob (CityCatalog.cpp layout) for one
    /// perm entry and merges it into the city catalog.
    @discardableResult
    nonisolated static func accumulateCatalog(
        perm: Data, entryIndex: Int, into catalog: inout CityCatalogData)
        -> [(UInt32, String)]
    {
        var blobSize = 0
        let queried = perm.withUnsafeBytes { buffer in
            sdieParseCatalogEntry(
                buffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                buffer.count, Int32(entryIndex), nil, 0, &blobSize)
        }
        guard queried != 0, blobSize > 16 else { return [] }
        var blob = Data(count: blobSize)
        var written = 0
        let status = perm.withUnsafeBytes { permBuffer in
            blob.withUnsafeMutableBytes { blobBuffer in
                sdieParseCatalogEntry(
                    permBuffer.baseAddress?
                        .assumingMemoryBound(to: UInt8.self),
                    permBuffer.count, Int32(entryIndex),
                    blobBuffer.baseAddress?
                        .assumingMemoryBound(to: UInt8.self),
                    blobBuffer.count, &written)
            }
        }
        guard status != 0, written == blobSize else { return [] }
        let bytes = [UInt8](blob)
        var cursor = 0
        func readU32() -> UInt32? {
            guard cursor + 4 <= bytes.count else { return nil }
            defer { cursor += 4 }
            return UInt32(bytes[cursor]) |
                (UInt32(bytes[cursor + 1]) << 8) |
                (UInt32(bytes[cursor + 2]) << 16) |
                (UInt32(bytes[cursor + 3]) << 24)
        }
        func readF32() -> Float? {
            guard let bits = readU32() else { return nil }
            return Float(bitPattern: bits)
        }
        guard readU32() == 0x54434453,
              let sceneCount = readU32(),
              let meshIdCount = readU32(),
              let textureIdCount = readU32() else { return [] }
        catalog.cataloguedEntries += 1
        for _ in 0..<sceneCount {
            guard let nameLength = readU32(),
                  cursor + Int(nameLength) <= bytes.count else { return [] }
            let name = String(
                bytes: Array(bytes[cursor..<(cursor + Int(nameLength))]),
                encoding: .ascii) ?? ""
            cursor += Int(nameLength)
            guard let resourceId = readU32(),
                  let sceneEntry = readU32() else { return [] }
            var bbox: [Float] = []
            for _ in 0..<6 {
                guard let value = readF32() else { return [] }
                bbox.append(value)
            }
            guard let instanceCount = readU32(),
                  let refCount = readU32() else { return [] }
            var refIds: [UInt32] = []
            refIds.reserveCapacity(Int(refCount))
            for _ in 0..<refCount {
                guard let refId = readU32() else { return [] }
                refIds.append(refId)
            }
            catalog.scenes.append(CatalogSceneData(
                name: name, resourceId: resourceId,
                entryIndex: Int(Int32(bitPattern: sceneEntry)),
                worldBBox: bbox, instanceCount: Int(instanceCount),
                refModelIds: refIds))
        }
        for _ in 0..<meshIdCount {
            guard let meshId = readU32() else { return [] }
            if catalog.meshEntryById[String(meshId)] == nil {
                catalog.meshEntryById[String(meshId)] = entryIndex
            }
        }
        for _ in 0..<textureIdCount {
            guard let textureId = readU32() else { return [] }
            if catalog.textureEntryById[String(textureId)] == nil {
                catalog.textureEntryById[String(textureId)] = entryIndex
            }
        }
        var namedTextures: [(UInt32, String)] = []
        if let namedCount = readU32() {
            for _ in 0..<namedCount {
                guard let textureId = readU32(),
                      let nameLength = readU32(),
                      cursor + Int(nameLength) <= bytes.count
                else { break }
                let name = String(
                    bytes: Array(
                        bytes[cursor..<(cursor + Int(nameLength))]),
                    encoding: .ascii) ?? ""
                cursor += Int(nameLength)
                if !name.isEmpty {
                    namedTextures.append((textureId, name))
                }
            }
        }
        return namedTextures
    }

    private struct PermTempExtraction {
        var textures: [RealTexturePreview] = []
        var meshes: [RealMesh] = []
        var scenes: [SceneData] = []
        var materialSlots: [String] = []
        var descriptors = 0
        var materials = 0
        var streams = 0
        var meshInfos = 0
        var skeletons = 0
        var summary = ""
    }

    /// Walks UFG chunks (16-byte header, size1 at +4, resource header
    /// with 36-byte name at +28) and returns whole chunks by name.
    nonisolated private static func extractNamedChunks(
        payload: Data, names: Set<String>) -> [String: Data]
    {
        var found: [String: Data] = [:]
        var offset = 0
        func word(_ at: Int) -> UInt32 {
            payload.withUnsafeBytes { buffer in
                buffer.baseAddress!.advanced(by: at)
                    .loadUnaligned(as: UInt32.self).littleEndian
            }
        }
        while offset + 80 <= payload.count {
            let size1 = Int(word(offset + 4))
            let fourth = Int(word(offset + 12))
            let total = 16 + size1
            guard size1 > 64, offset + total <= payload.count else { break }
            var resourceBase = offset + 16
            if fourth > 0 && fourth + 64 <= size1 { resourceBase += fourth }
            if resourceBase + 64 <= offset + total {
                let nameData = payload.subdata(
                    in: (resourceBase + 28)..<(resourceBase + 64))
                let nameBytes = nameData.prefix { $0 != 0 }
                if let name = String(bytes: Array(nameBytes),
                                     encoding: .ascii),
                   names.contains(name), found[name] == nil {
                    found[name] = payload.subdata(
                        in: offset..<(offset + total))
                    if found.count == names.count { break }
                }
            }
            offset += total
        }
        return found
    }

    /// Decodes one Game.big entry on demand (city streaming):
    /// perm + paired temp, then the perm/temp parser with big
    /// limits. Only wanted meshes (empty set = all) and their
    /// diffuse textures are returned.
    nonisolated static func decodeCityEntry(
        rootURL: URL, catalog: CityCatalogData,
        entriesBySize: [UInt32: [BixEntryDiagnostic]],
        entryIndex: Int, wantedMeshIds: Set<UInt32>?)
        -> StreamedCityEntry?
    {
        guard entryIndex >= 0, entryIndex < catalog.gameEntries.count
        else { return nil }
        let entry = catalog.gameEntries[entryIndex]
        let didStartAccess = rootURL.startAccessingSecurityScopedResource()
        defer {
            if didStartAccess {
                rootURL.stopAccessingSecurityScopedResource()
            }
        }
        let bigURL = rootURL.appendingPathComponent(
            catalog.gameBigRelativePath)
        guard let handle = try? FileHandle(forReadingFrom: bigURL)
        else { return nil }
        defer { try? handle.close() }
        let bigSize = (try? FileManager.default.attributesOfItem(
            atPath: bigURL.path)[.size] as? NSNumber)?
            .uint64Value ?? 0
        func decode(_ candidate: BixEntryDiagnostic) -> Data? {
            func readRegion(_ offset: UInt64, _ length: UInt64) -> Data {
                guard offset < bigSize, length > 0 else { return Data() }
                let capped = min(length, bigSize - offset)
                do {
                    try handle.seek(toOffset: offset)
                    return try handle.read(upToCount: Int(capped)) ?? Data()
                } catch {
                    return Data()
                }
            }
            if candidate.compressedLengthBytes == 0 {
                let payload = readRegion(
                    candidate.payloadOffsetBytes,
                    UInt64(candidate.decompressedLength))
                return payload.count == Int(candidate.decompressedLength)
                    ? payload : nil
            }
            let window = max(candidate.qcmpLengthBytes,
                             UInt64(candidate.loadOffset) + 64)
            let region = readRegion(
                candidate.payloadOffsetBytes, min(window, 16_777_216))
            var magicOffsets: [Int] = []
            for magic in [Data([0x51, 0x43, 0x4D, 0x50]),
                          Data([0x50, 0x4D, 0x43, 0x51])] {
                var searchStart = region.startIndex
                while magicOffsets.count < 64,
                      let found = region.range(
                        of: magic, in: searchStart..<region.endIndex) {
                    magicOffsets.append(region.distance(
                        from: region.startIndex, to: found.lowerBound))
                    searchStart = region.index(after: found.lowerBound)
                }
            }
            for magicOffset in magicOffsets.sorted() {
                let qcmpData = readRegion(
                    candidate.payloadOffsetBytes + UInt64(magicOffset),
                    candidate.qcmpLengthBytes)
                var output = Data(count: Int(candidate.decompressedLength))
                var outputSize = 0
                var uncompressedHash: UInt64 = 0
                var compressed: Int64 = 0
                var uncompressed: Int64 = 0
                var isBigEndian: Int32 = 0
                var consumed = 0
                var errorBuffer = [CChar](repeating: 0, count: 256)
                let status = qcmpData.withUnsafeBytes { inputBuffer in
                    output.withUnsafeMutableBytes { outputBuffer in
                        sdieQcmpDecompress(
                            inputBuffer.baseAddress?
                                .assumingMemoryBound(to: UInt8.self),
                            inputBuffer.count,
                            outputBuffer.baseAddress?
                                .assumingMemoryBound(to: UInt8.self),
                            outputBuffer.count,
                            &outputSize, &uncompressedHash,
                            &compressed, &uncompressed, &isBigEndian,
                            &consumed, &errorBuffer, errorBuffer.count)
                    }
                }
                if status != 0 &&
                    outputSize == Int(candidate.decompressedLength) {
                    return output
                }
            }
            return nil
        }
        func isTemp(_ data: Data) -> Bool {
            data.count >= 16 && data[0] == 0xD7 && data[1] == 0xCD &&
                data[2] == 0x73 && data[3] == 0x5E
        }
        guard let perm = decode(entry), !isTemp(perm) else { return nil }
        let required = perm.withUnsafeBytes { buffer in
            sdiePermTempRequiredSize(
                buffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                buffer.count)
        }
        var temp = Data()
        if required > 0 {
            // Exact hash-XOR pairing first (see sampleAssets);
            // size-only fallback for archives without the rule.
            let hashPartner = entry.rawWords.first.flatMap { hash in
                catalog.gameEntries.first {
                    $0.rawWords.first == hash ^ 0xEF5D0004
                }
            }
            let partners = hashPartner.map { [$0] } ??
                (entriesBySize[UInt32(clamping: required)] ?? [])
            for partner in partners where partner.index != entry.index {
                if let decoded = decode(partner), isTemp(decoded) {
                    temp = decoded
                    break
                }
            }
        }
        // UI entries pack up to 164 small textures (entry 1028);
        // the city cap of 96 would drop HUD ring/markers, whose
        // names rank low in the diffuse-oriented texture score.
        let isUIArchive = catalog.gameBigRelativePath
            .lowercased().hasSuffix("ui.big")
        guard let extracted = parsePermTemp(
            perm: perm, temp: temp,
            archivePath: catalog.gameBigRelativePath, entry: entry,
            bigLimits: true,
            maxTexturesOverride: isUIArchive ? 256 : 0) else { return nil }
        // nil = all meshes (UI decoder). An explicit empty set
        // means scene placement only: the old empty=all rule
        // made every prefetch entry decode all its meshes and
        // textures, starving the pool for the street at Wei.
        let meshes = wantedMeshIds.map { wanted in
            extracted.meshes.filter {
                wanted.contains($0.resourceId)
            }
        } ?? extracted.meshes
        let diffuseIds = Set(meshes.map { $0.diffuseTextureId })
        // Road/ground materials pick _N/_S slots as "diffuse"
        // (offline census); the real diffuse is the _D sibling
        // with the same stem. Keep those siblings so the
        // renderer's stem swap finds real asphalt/pavers.
        let diffuseStems = Set(extracted.textures
            .filter { diffuseIds.contains($0.resourceId) }
            .map { texture -> String in
                let upper = texture.name.uppercased()
                for suffix in ["_N", "_S"] where upper.hasSuffix(suffix) {
                    return String(upper.dropLast(suffix.count))
                }
                return upper
            })
        let textures = extracted.textures.filter { texture in
            let upper = texture.name.uppercased()
            let isDiffuseSibling = upper.hasSuffix("_D") &&
                diffuseStems.contains(
                    String(upper.dropLast(2)))
            // _N sibling of a diffuse stem: without it the
            // renderer's _D->_N name pairing almost never hits
            // for streamed city (flat walls/ground). _S is never
            // kept: specular maps must not pose as diffuse.
            let isNormalSibling = upper.hasSuffix("_N") &&
                diffuseStems.contains(
                    String(upper.dropLast(2)))
            // UI entries have no meshes; keep their textures too.
            return ((diffuseIds.isEmpty && wantedMeshIds == nil) ||
                    diffuseIds.contains(texture.resourceId) ||
                    isDiffuseSibling || isNormalSibling) &&
                !upper.hasSuffix("_S") && !upper.contains("_S_")
        }
        return StreamedCityEntry(
            entryIndex: entryIndex, scenes: extracted.scenes,
            meshes: meshes, textures: textures)
    }

    /// Calls the C++ perm/temp pair parser (separate perm and temp
    /// entries) and decodes its serialized blob (layout in PermTemp.cpp).
    nonisolated private static func parsePermTemp(
        perm: Data, temp: Data,
        archivePath: String, entry: BixEntryDiagnostic,
        bigLimits: Bool = false,
        maxTexturesOverride: Int = 0) -> PermTempExtraction?
    {
        // Scene entries and their ref-target entries carry hundreds of
        // submeshes; the diagnostic default (24) would drop the city.
        // 384 (was 160): cross-entry diffuse textures rank behind
        // same-entry materials in the C++ cap, so a low cap turned
        // streamed facades into fallback grey (offline census:
        // 419-563 unique diffuse textures per district ring).
        let maxTextures = maxTexturesOverride > 0
            ? maxTexturesOverride : (bigLimits ? 384 : 0)
        let maxMeshes = bigLimits ? 4096 : 0
        let maxVertices = bigLimits ? 4_000_000 : 0
        let maxIndices = bigLimits ? 12_000_000 : 0
        var blobSize = 0
        var summaryBuffer = [CChar](repeating: 0, count: 512)
        let query = perm.withUnsafeBytes { permBuffer in
            temp.withUnsafeBytes { tempBuffer in
                sdieParsePermTempLimits(
                    permBuffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                    permBuffer.count,
                    tempBuffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                    tempBuffer.count, maxTextures, maxMeshes,
                    maxVertices, maxIndices, nil, 0, &blobSize,
                    &summaryBuffer, summaryBuffer.count)
            }
        }
        guard query != 0, blobSize > 0, blobSize <= 268_435_456 else { return nil }
        var blob = Data(count: blobSize)
        var actualSize = 0
        let status = perm.withUnsafeBytes { permBuffer in
            temp.withUnsafeBytes { tempBuffer in
                blob.withUnsafeMutableBytes { output in
                    sdieParsePermTempLimits(
                        permBuffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                        permBuffer.count,
                        tempBuffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                        tempBuffer.count, maxTextures, maxMeshes,
                        maxVertices, maxIndices,
                        output.baseAddress?.assumingMemoryBound(to: UInt8.self),
                        output.count, &actualSize,
                        &summaryBuffer, summaryBuffer.count)
                }
            }
        }
        guard status != 0, actualSize == blobSize else { return nil }

        var cursor = 0
        func readU32() -> UInt32? {
            guard cursor + 4 <= blob.count else { return nil }
            let value = blob.withUnsafeBytes { buffer -> UInt32 in
                let base = buffer.baseAddress!.advanced(by: cursor)
                return base.loadUnaligned(as: UInt32.self).littleEndian
            }
            cursor += 4
            return value
        }
        func readF32() -> Float? {
            guard let bits = readU32() else { return nil }
            return Float(bitPattern: bits)
        }
        func readBytes(_ count: Int) -> Data? {
            guard count >= 0, cursor + count <= blob.count else { return nil }
            defer { cursor += count }
            return blob.subdata(in: cursor..<(cursor + count))
        }
        guard let magic = readBytes(4),
              magic == Data([0x53, 0x44, 0x50, 0x54]), // "SDPT"
              readU32() == 8,
              let textureCount = readU32(),
              let meshCount = readU32(),
              let descriptors = readU32(),
              let materials = readU32(),
              let streams = readU32(),
              let meshInfos = readU32(),
              let skeletons = readU32(),
              readU32() != nil, // chunk count
              let summaryLength = readU32(),
              let summaryData = readBytes(Int(summaryLength))
        else { return nil }

        var extraction = PermTempExtraction()
        extraction.descriptors = Int(descriptors)
        extraction.materials = Int(materials)
        extraction.streams = Int(streams)
        extraction.meshInfos = Int(meshInfos)
        extraction.skeletons = Int(skeletons)
        extraction.summary = String(data: summaryData, encoding: .utf8) ?? ""
        guard let slotCount = readU32() else { return extraction }
        for _ in 0..<slotCount {
            guard let slotType = readU32(),
                  let slotTextureId = readU32(),
                  let slotMaterialId = readU32() else { return extraction }
            extraction.materialSlots.append(
                String(format: "0x%08X", slotType) +
                "->tex\(slotTextureId)@mat\(slotMaterialId)")
        }

        for _ in 0..<textureCount {
            guard let resourceId = readU32(),
                  let width = readU32(),
                  let height = readU32(),
                  let formatCode = readU32(),
                  let nameLength = readU32(),
                  let nameData = readBytes(Int(nameLength)),
                  let validationScore = readU32(),
                  let interpretationLength = readU32(),
                  let interpretationData = readBytes(Int(interpretationLength)),
                  let rgbaLength = readU32(),
                  let rgba = readBytes(Int(rgbaLength)),
                  let bcLength = readU32(),
                  let bc = readBytes(Int(bcLength))
            else { return extraction }
            guard let variantCount = readU32() else { return extraction }
            var variants: [TextureVariantPreview] = []
            for _ in 0..<variantCount {
                guard let variantScore = readU32(),
                      let variantWidth = readU32(),
                      let variantHeight = readU32(),
                      let variantLabelLength = readU32(),
                      let variantLabelData = readBytes(Int(variantLabelLength)),
                      let variantRgbaLength = readU32(),
                      let variantRgba = readBytes(Int(variantRgbaLength))
                else { return extraction }
                variants.append(TextureVariantPreview(
                    score: Int(variantScore),
                    interpretation: String(data: variantLabelData, encoding: .utf8) ?? "",
                    width: Int(variantWidth),
                    height: Int(variantHeight),
                    rgbaData: variantRgba))
            }
            let format = formatCode == 0 ? "RGBA32" : formatCode == 1 ? "DXT1"
                : formatCode == 2 ? "DXT3" : "DXT5"
            var preview = RealTexturePreview(
                archivePath: archivePath,
                entryIndex: entry.index,
                hashHex: entry.hashHex,
                format: "Perm/Temp " + format,
                width: Int(width),
                height: Int(height),
                rgbaData: rgba,
                bc7Data: nil,
                resourceId: resourceId,
                name: String(data: nameData, encoding: .utf8) ?? "",
                validationScore: Int(validationScore),
                interpretation: String(data: interpretationData, encoding: .utf8) ?? "")
            preview.variants = variants
            if !bc.isEmpty, formatCode >= 1, formatCode <= 3 {
                preview.bcData = bc
                preview.bcFormat = Int(formatCode)
            }
            extraction.textures.append(preview)
        }
        for _ in 0..<meshCount {
            guard let meshNameLength = readU32(),
                  let meshNameData = readBytes(Int(meshNameLength)),
                  let meshResourceId = readU32(),
                  let materialId = readU32(),
                  let diffuseId = readU32(),
                  let textureIndexRaw = readU32(),
                  let vertexCount = readU32(),
                  let indexCount = readU32(),
                  let minX = readF32(), let minY = readF32(), let minZ = readF32(),
                  let maxX = readF32(), let maxY = readF32(), let maxZ = readF32(),
                  let vertexData = readBytes(Int(vertexCount) * 32)
            else { return extraction }
            var indices: [UInt32] = []
            indices.reserveCapacity(Int(indexCount))
            for _ in 0..<indexCount {
                guard let index = readU32() else { return extraction }
                indices.append(index)
            }
            extraction.meshes.append(RealMesh(
                name: String(data: meshNameData, encoding: .utf8) ?? "",
                resourceId: meshResourceId,
                archivePath: archivePath,
                entryIndex: entry.index,
                hashHex: entry.hashHex,
                materialId: materialId,
                diffuseTextureId: diffuseId,
                textureIndex: Int(Int32(bitPattern: textureIndexRaw)),
                vertexData: vertexData,
                indices: indices,
                boundsMin: SIMD3(minX, minY, minZ),
                boundsMax: SIMD3(maxX, maxY, maxZ)))
        }
        // v6: scene placement chunks.
        if let sceneCount = readU32() {
            for _ in 0..<sceneCount {
                guard let nameLength = readU32(),
                      let nameData = readBytes(Int(nameLength)),
                      let sceneId = readU32() else { break }
                var bbox: [Float] = []
                for _ in 0..<6 { bbox.append(readF32() ?? 0) }
                let formulaOk = (readU32() ?? 0) != 0
                var refs: [SceneRef] = []
                let refCount = Int(readU32() ?? 0)
                for _ in 0..<refCount {
                    guard let modelId = readU32(),
                          let refNameLength = readU32(),
                          let refNameData = readBytes(Int(refNameLength))
                    else { break }
                    refs.append(SceneRef(
                        modelId: modelId,
                        name: String(data: refNameData, encoding: .utf8) ?? ""))
                }
                var instances: [SceneInstance] = []
                let instanceCount = Int(readU32() ?? 0)
                instances.reserveCapacity(instanceCount)
                for _ in 0..<instanceCount {
                    guard let instanceId = readU32(),
                          let w1 = readU32(),
                          let w2 = readU32(),
                          let refIndexRaw = readU32() else { break }
                    var matrix: [Float] = []
                    for _ in 0..<16 { matrix.append(readF32() ?? 0) }
                    var box: [Float] = []
                    for _ in 0..<6 { box.append(readF32() ?? 0) }
                    instances.append(SceneInstance(
                        id: instanceId, w1: w1, w2: w2,
                        refIndex: Int(Int32(bitPattern: refIndexRaw)),
                        matrix: matrix, box: box))
                }
                extraction.scenes.append(SceneData(
                    name: String(data: nameData, encoding: .utf8) ?? "",
                    resourceId: sceneId, worldBBox: bbox,
                    sizeFormulaOk: formulaOk, refs: refs,
                    instances: instances, entryIndex: entry.index))
            }
        }
        // v7: skinning tail, one record per mesh in mesh order.
        for meshIndex in extraction.meshes.indices {
            guard let paletteCount = readU32() else { break }
            var palette: [String] = []
            var paletteOk = true
            for _ in 0..<paletteCount {
                guard let nameLength = readU32(),
                      let nameData = readBytes(Int(nameLength)) else {
                    paletteOk = false
                    break
                }
                palette.append(String(data: nameData, encoding: .utf8) ?? "")
            }
            guard paletteOk, let skinByteCount = readU32(),
                  let skin = readBytes(Int(skinByteCount)) else { break }
            extraction.meshes[meshIndex].paletteBoneNames = palette
            extraction.meshes[meshIndex].skinData = skin
        }
        return extraction
    }

    nonisolated private static func makeTexturePreview(
        payload: Data,
        type: String,
        archivePath: String,
        entry: BixEntryDiagnostic) -> RealTexturePreview?
    {
        if type == "DDS texture" {
            var outputSize = 0
            var width: UInt32 = 0
            var height: UInt32 = 0
            var isBc7: Int32 = 0
            var formatBuffer = [CChar](repeating: 0, count: 64)
            var errorBuffer = [CChar](repeating: 0, count: 256)
            let queryStatus = payload.withUnsafeBytes { buffer in
                sdieDecodeDds(
                    buffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                    buffer.count, nil, 0, &outputSize, &width, &height,
                    &isBc7, &formatBuffer, formatBuffer.count,
                    &errorBuffer, errorBuffer.count)
            }
            guard queryStatus != 0, width >= 64, height >= 64,
                  outputSize > 0, outputSize <= 268_435_456 else {
                return nil
            }
            var output = Data(count: outputSize)
            var actualSize = 0
            let status = payload.withUnsafeBytes { input in
                output.withUnsafeMutableBytes { destination in
                    sdieDecodeDds(
                        input.baseAddress?.assumingMemoryBound(to: UInt8.self),
                        input.count,
                        destination.baseAddress?.assumingMemoryBound(to: UInt8.self),
                        destination.count, &actualSize, &width, &height,
                        &isBc7, &formatBuffer, formatBuffer.count,
                        &errorBuffer, errorBuffer.count)
                }
            }
            guard status != 0, actualSize == outputSize else { return nil }
            return RealTexturePreview(
                archivePath: archivePath,
                entryIndex: entry.index,
                hashHex: entry.hashHex,
                format: "DDS " + String(cString: formatBuffer),
                width: Int(width),
                height: Int(height),
                rgbaData: isBc7 == 0 ? output : nil,
                bc7Data: isBc7 != 0 ? output : nil)
        }
        if type == "PNG image" || type == "JPEG image" {
            guard let image = UIImage(data: payload),
                  let cgImage = image.cgImage,
                  cgImage.width >= 64, cgImage.height >= 64,
                  let rgba = rgbaData(from: cgImage) else {
                return nil
            }
            return RealTexturePreview(
                archivePath: archivePath,
                entryIndex: entry.index,
                hashHex: entry.hashHex,
                format: type,
                width: cgImage.width,
                height: cgImage.height,
                rgbaData: rgba,
                bc7Data: nil)
        }
        return nil
    }

    nonisolated private static func rgbaData(from image: CGImage) -> Data? {
        let width = image.width
        let height = image.height
        guard width > 0, height > 0, width <= 8192, height <= 8192 else {
            return nil
        }
        var data = Data(count: width * height * 4)
        let success = data.withUnsafeMutableBytes { buffer -> Bool in
            guard let context = CGContext(
                data: buffer.baseAddress,
                width: width,
                height: height,
                bitsPerComponent: 8,
                bytesPerRow: width * 4,
                space: CGColorSpaceCreateDeviceRGB(),
                bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)
            else { return false }
            context.draw(image, in: CGRect(x: 0, y: 0, width: width, height: height))
            return true
        }
        return success ? data : nil
    }

    nonisolated private static func hexPrefix(_ data: Data) -> String {
        let prefix = data.prefix(16)
        return prefix.isEmpty
            ? "none"
            : prefix.map { String(format: "%02X", $0) }.joined(separator: " ")
    }

    nonisolated private static func chunkHeader(_ data: Data) -> ChunkHeaderDiagnostic? {
        var typeId: UInt32 = 0
        var size1: UInt32 = 0
        var size2: UInt32 = 0
        var fourth: UInt32 = 0
        var within: Int32 = 0
        let present = data.withUnsafeBytes { buffer in
            sdieParseChunkHeader(
                buffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                buffer.count, &typeId, &size1, &size2, &fourth, &within)
        }
        guard present != 0 else { return nil }
        return ChunkHeaderDiagnostic(
            typeIdHex: String(format: "0x%08X", typeId),
            declaredSize1: size1,
            declaredSize2: size2,
            fourthWord: fourth,
            sizesWithinPayload: within != 0)
    }

    nonisolated private static func analyzeChunks(
        _ data: Data) -> (summary: String?, candidates: Int)
    {
        var buffer = [CChar](repeating: 0, count: 512)
        var chunkCount: Int32 = 0
        var maxDepth: Int32 = 0
        var candidateCount: Int32 = 0
        let status = data.withUnsafeBytes { bytes in
            sdieAnalyzeChunks(
                bytes.baseAddress?.assumingMemoryBound(to: UInt8.self),
                bytes.count, &buffer, buffer.count,
                &chunkCount, &maxDepth, &candidateCount)
        }
        guard status != 0 else { return (nil, 0) }
        let summary = String(cString: buffer)
        return (summary.isEmpty ? nil : summary, Int(candidateCount))
    }

    nonisolated private static func embeddedImages(
        in data: Data, region: String) -> [EmbeddedImageDiagnostic]
    {
        var results: [EmbeddedImageDiagnostic] = []
        var searchStart = 0
        while results.count < 4, searchStart < data.count {
            let slice = data.subdata(in: searchStart..<data.count)
            guard let found = embeddedImage(in: slice, region: region) else {
                break
            }
            results.append(EmbeddedImageDiagnostic(
                region: region, type: found.type,
                offset: searchStart + found.offset, dds: found.dds))
            searchStart += found.offset + 4
        }
        return results
    }

    nonisolated private static func embeddedImage(
        in data: Data, region: String) -> EmbeddedImageDiagnostic?
    {
        var offset = 0
        var width: UInt32 = 0
        var height: UInt32 = 0
        var mipMapCount: UInt32 = 0
        var fourCcBuffer = [CChar](repeating: 0, count: 8)
        var dxgiFormat: Int64 = -1
        let kind = data.withUnsafeBytes { buffer in
            sdieFindEmbeddedImage(
                buffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                buffer.count, &offset, &width, &height, &mipMapCount,
                &fourCcBuffer, fourCcBuffer.count, &dxgiFormat)
        }
        let type = sdieResourceKindName(kind).map { String(cString: $0) } ?? "Unknown"
        guard type != "Unknown" else { return nil }
        let dds = type == "DDS texture"
            ? DdsSampleInfo(
                width: width, height: height, mipMapCount: mipMapCount,
                fourCc: String(cString: fourCcBuffer),
                dxgiFormat: dxgiFormat >= 0 ? dxgiFormat : nil)
            : nil
        return EmbeddedImageDiagnostic(
            region: region, type: type, offset: offset, dds: dds)
    }

    nonisolated private static func classifyPayload(
        _ data: Data) -> (type: String, dds: DdsSampleInfo?)
    {
        var width: UInt32 = 0
        var height: UInt32 = 0
        var mipMapCount: UInt32 = 0
        var fourCcBuffer = [CChar](repeating: 0, count: 8)
        var dxgiFormat: Int64 = -1
        let kind = data.withUnsafeBytes { buffer in
            sdieClassifyResource(
                buffer.baseAddress?.assumingMemoryBound(to: UInt8.self),
                buffer.count,
                &width,
                &height,
                &mipMapCount,
                &fourCcBuffer,
                fourCcBuffer.count,
                &dxgiFormat)
        }
        let type = sdieResourceKindName(kind).map { String(cString: $0) } ?? "Unknown"
        let dds = type == "DDS texture"
            ? DdsSampleInfo(
                width: width,
                height: height,
                mipMapCount: mipMapCount,
                fourCc: String(cString: fourCcBuffer),
                dxgiFormat: dxgiFormat >= 0 ? dxgiFormat : nil)
            : nil
        return (type, dds)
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
                Text("Main path: copy SleepingDogs into the SD Engine folder in Files. The app auto-scans Documents/SleepingDogs and Documents on launch and searches for a real texture. Picker routes remain as fallbacks. The scan is read-only.")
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
            if !result.duplicateArchiveFiles.isEmpty {
                Text("Duplicate archives excluded: \(result.duplicateArchiveFiles.joined(separator: ", "))")
                    .foregroundStyle(.orange)
            }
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
                            Text("#\(entry.index) hash \(entry.hashHex) · offset \(entry.payloadOffsetBytes) · loadOffset \(entry.loadOffset) · compressed \(entry.compressedLengthBytes) · extra \(entry.compressedExtra) · decompressed \(entry.decompressedLength)")
                                .font(.caption.monospaced())
                                .textSelection(.enabled)
                            Text("raw: \(entry.rawWords.map { String(format: "0x%08X", $0) }.joined(separator: " "))")
                                .font(.caption2.monospaced())
                                .foregroundStyle(.secondary)
                                .textSelection(.enabled)
                        }
                        ForEach(bix.assetSamples) { sample in
                            Text("Sample #\(sample.entryIndex) \(sample.hashHex) · prefix \(sample.prefixLengthBytes) B (\(sample.prefixType)) · \(sample.qcmpMode) · \(sample.recognizedType) · compressed \(sample.compressedLengthBytes)+\(sample.compressedExtra) → decompressed \(sample.decompressedLength)")
                                .font(.caption.monospaced())
                                .textSelection(.enabled)
                            if let chunk = sample.chunk ?? sample.prefixChunk {
                                Text("chunk \(chunk.typeIdHex) · sizes \(chunk.declaredSize1)/\(chunk.declaredSize2) · fourth \(chunk.fourthWord)")
                                    .font(.caption2.monospaced())
                                    .foregroundStyle(.secondary)
                            }
                            if let embedded = sample.embeddedImage {
                                Text("embedded \(embedded.type) in \(embedded.region) at offset \(embedded.offset)")
                                    .font(.caption.monospaced())
                                    .foregroundStyle(.green)
                            }
                            if let dds = sample.dds {
                                Text("DDS \(dds.width)×\(dds.height) · mipmaps \(dds.mipMapCount) · FourCC \(dds.fourCc)\(dds.dxgiFormat.map { " · DXGI \($0)" } ?? "")")
                                    .font(.caption.monospaced())
                                    .foregroundStyle(.secondary)
                            }
                            Text("prefix bytes: \(sample.prefixFirstBytesHex) · payload bytes: \(sample.firstBytesHex)")
                                .font(.caption2.monospaced())
                                .foregroundStyle(.secondary)
                                .textSelection(.enabled)
                            if let error = sample.error {
                                Text("Sample error: \(error)")
                                    .font(.caption)
                                    .foregroundStyle(.orange)
                            }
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

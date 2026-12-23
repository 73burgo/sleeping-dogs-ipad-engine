#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sdie {

enum class GameDataCategory : std::uint8_t {
    ExecutableOrLibrary = 0,
    BigArchive,
    BixIndex,
    WwisePackage,
    Video,
    Config,
    Other,
    Count
};

enum class GameEdition : std::uint8_t {
    Unknown,
    Original2012,
    DefinitiveEdition,
    MixedOrIncomplete
};

struct GameDataFile {
    std::string relativePath;
    std::uint64_t sizeBytes = 0;
};

struct CategorySummary {
    std::uint64_t fileCount = 0;
    std::uint64_t sizeBytes = 0;
};

struct GameDataSummary {
    GameEdition edition = GameEdition::Unknown;
    std::uint64_t totalFiles = 0;
    std::uint64_t totalSizeBytes = 0;
    std::array<CategorySummary, static_cast<std::size_t>(GameDataCategory::Count)> categories{};
    std::vector<GameDataFile> largestFiles;
    std::vector<std::string> missingCoreFiles;
    std::vector<std::string> warnings;
    std::vector<std::string> languagePackages;
    std::vector<std::string> optionalFilesPresent;
    std::vector<std::string> notes;
    bool germanVersionLikely = false;
};

[[nodiscard]] GameDataCategory classifyGameDataPath(std::string_view relativePath);
[[nodiscard]] std::string_view gameDataCategoryName(GameDataCategory category) noexcept;
[[nodiscard]] std::string_view gameEditionName(GameEdition edition) noexcept;
[[nodiscard]] GameDataSummary summarizeGameData(const std::vector<GameDataFile>& files);

// Read-only validation of the BIX index header. The layout below was
// verified against Burhan's real German-2012 `UI.bix` (50,616 bytes,
// 2,103 entries): the header is 144 bytes, not the 192 bytes previously
// taken from the Watto specification. The BIG payload itself is not
// parsed here: its directory lives in the paired BIX.
struct BixHeaderInfo {
    bool valid = false;
    // Both length fields at offsets 4 and 8 store actualFileSize - 16 in
    // the verified file (50,600 for a 50,616-byte BIX).
    std::uint32_t declaredLengthMinus16 = 0;
    std::uint32_t entryCount = 0;
    // Raw value at offset 92. In the verified file it is 52, relative to
    // the field position: 92 + 52 = 144, where the entries begin.
    std::uint32_t entriesOffsetRaw = 0;
    std::uint64_t directoryOffset = 0;
    std::uint64_t minimumFileSize = 0;
    std::string archiveName;
    std::string debugName;
    std::string error;
};

inline constexpr std::size_t bixHeaderSize = 144;
inline constexpr std::size_t bixEntrySize = 24;
inline constexpr std::size_t bixDebugNameOffset = 44;
inline constexpr std::size_t bixEntryCountOffset = 88;
inline constexpr std::size_t bixEntriesOffsetFieldOffset = 92;
inline constexpr std::size_t bixArchiveNameOffset = 112;
inline constexpr std::size_t bixArchiveNameSize = 32;

[[nodiscard]] BixHeaderInfo parseBixHeader(const std::uint8_t* data,
                                           std::size_t dataSize,
                                           std::uint64_t actualFileSize);

// One 24-byte BIX directory record: six little-endian 32-bit words.
// Field names follow Gibbed.SleepingDogs (BigFileIndex.Entry/BigFileSize,
// zlib licence, Rick/"gibbed"): id, offsetRaw (payload offset = raw << 2),
// loadOffset, compressedSize, compressedExtra, uncompressedSize. This
// replaces the earlier Watto-derived reading (compressed length as a sum of
// two words), which would have read the wrong byte count from the BIG.
// Header layout is verified against Burhan's real UI.bix; payload
// semantics still need confirmation against the paired UI.big.
struct BixDirectoryEntry {
    std::array<std::uint32_t, 6> rawWords{};
    std::uint32_t hash = 0;
    std::uint32_t payloadOffsetWords = 0;
    std::uint64_t payloadOffsetBytes = 0;
    std::uint32_t loadOffset = 0;
    std::uint32_t compressedLength = 0;
    std::uint64_t compressedLengthBytes = 0;
    std::uint32_t compressedExtra = 0;
    std::uint32_t decompressedLength = 0;
    // Layout verified against Burhan's 0.7.2 report: the nominal stored
    // region of a compressed entry is `compressedLength +
    // compressedExtra` bytes at the payload offset. Inside that region a
    // variable-length perm/chunk prefix precedes the QCMP magic; the
    // prefix length is therefore unknown until the region is read, so
    // `prefixLengthBytes` stays 0 here and `qcmpOffsetBytes` initially
    // points at the entry. `qcmpLengthBytes` is the number of bytes to
    // read starting at the magic (header compressed size plus extra),
    // which can extend past the nominal stored region. `loadOffset` is
    // only the logical perm/temp split inside the decompressed buffer,
    // never a stored prefix length. Uncompressed entries are stored
    // directly with `decompressedLength` bytes.
    std::uint64_t prefixLengthBytes = 0;
    std::uint64_t qcmpOffsetBytes = 0;
    std::uint64_t qcmpLengthBytes = 0;
    std::uint64_t storedLengthBytes = 0;
    bool payloadRangeWithinBig = false;
};

struct BigEntryLayout {
    std::uint64_t entryOffsetBytes = 0;
    std::uint64_t prefixOffsetBytes = 0;
    // Bytes before the QCMP magic; only known after resolving the magic
    // offset, 0 in the unresolved layout.
    std::uint64_t prefixLengthBytes = 0;
    std::uint64_t qcmpOffsetBytes = 0;
    // Bytes the QCMP object needs starting at the magic
    // (compressed + extra).
    std::uint64_t qcmpLengthBytes = 0;
    // Bytes actually readable from the magic, bounded by the BIG size.
    std::uint64_t qcmpReadLengthBytes = 0;
    // Nominal stored region (compressed + extra) in the unresolved
    // layout; prefix + QCMP length once resolved.
    std::uint64_t storedLengthBytes = 0;
    bool compressed = false;
};

[[nodiscard]] BigEntryLayout bigEntryLayout(const BixDirectoryEntry& entry) noexcept;

// Resolves a compressed entry once the QCMP magic offset inside the
// nominal stored region is known. The QCMP read length is bounded by
// `bigFileSize` so a header near the end of the archive yields a short
// read instead of an out-of-range access.
[[nodiscard]] BigEntryLayout resolveBigEntryLayout(
    const BixDirectoryEntry& entry,
    std::uint64_t qcmpMagicOffsetInEntry,
    std::uint64_t bigFileSize) noexcept;

struct BixDirectoryInfo {
    bool valid = false;
    BixHeaderInfo header;
    std::uint64_t directoryOffset = bixHeaderSize;
    std::uint64_t directoryBytes = 0;
    std::uint64_t trailingBytes = 0;
    std::size_t parsedEntryCount = 0;
    bool entryListTruncated = false;
    std::uint64_t entriesOutsideBig = 0;
    std::uint64_t zeroCompressedLengthEntries = 0;
    std::uint64_t zeroDecompressedLengthEntries = 0;
    std::uint64_t duplicateHashEntries = 0;
    std::vector<BixDirectoryEntry> entries;
    std::vector<std::string> warnings;
    std::string error;
};

// Parses a BIX byte sample that starts at the beginning of the file. The
// sample may contain only the header and a prefix of the directory; in that
// case `parsedEntryCount` reports how many complete entries were available.
// `actualBixFileSize` is used for header/trailing-byte validation, and the
// optional paired BIG size enables payload-range diagnostics without reading
// any BIG payload bytes. At most `maxEntriesToReturn` entries are stored.
[[nodiscard]] BixDirectoryInfo parseBixDirectory(
    const std::uint8_t* data,
    std::size_t dataSize,
    std::uint64_t actualBixFileSize,
    std::optional<std::uint64_t> pairedBigFileSize = std::nullopt,
    std::size_t maxEntriesToReturn = 1024);

} // namespace sdie

extern "C" {

// Stable numeric values match sdie::GameDataCategory.
int sdie_game_data_category(const char* relativePath);

} // extern "C"

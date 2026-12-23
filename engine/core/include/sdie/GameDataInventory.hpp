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

// Read-only validation of the publicly documented BIX index header. The BIG
// payload itself is not parsed here: its directory lives in the paired BIX.
struct BixHeaderInfo {
    bool valid = false;
    std::uint32_t declaredLengthPlus16 = 0;
    std::uint32_t entryCount = 0;
    std::uint64_t minimumFileSize = 0;
    std::string archiveName;
    std::string error;
};

inline constexpr std::size_t bixHeaderSize = 192;
inline constexpr std::size_t bixEntrySize = 24;

[[nodiscard]] BixHeaderInfo parseBixHeader(const std::uint8_t* data,
                                           std::size_t dataSize,
                                           std::uint64_t actualFileSize);

// One 24-byte BIX directory record: six little-endian 32-bit words.
// Field names follow Gibbed.SleepingDogs (BigFileIndex.Entry/BigFileSize,
// zlib licence, Rick/"gibbed"): id, offsetRaw (payload offset = raw << 2),
// loadOffset, compressedSize, compressedExtra, uncompressedSize. This
// replaces the earlier Watto-derived reading (compressed length as a sum of
// two words), which would have read the wrong byte count from the BIG.
// Verification against Burhan's real files is still pending.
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
    bool payloadRangeWithinBig = false;
};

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

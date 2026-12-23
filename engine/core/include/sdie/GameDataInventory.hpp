#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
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

} // namespace sdie

extern "C" {

// Stable numeric values match sdie::GameDataCategory.
int sdie_game_data_category(const char* relativePath);

} // extern "C"

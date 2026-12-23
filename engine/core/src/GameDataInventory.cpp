#include "sdie/GameDataInventory.hpp"

#include <algorithm>
#include <cctype>
#include <set>

namespace sdie {
namespace {

std::string lowercased(std::string_view value) {
    std::string result;
    result.reserve(value.size());
    for (const char character : value) {
        result.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(character))));
    }
    return result;
}

std::string fileNameLower(std::string_view path) {
    const std::size_t slash = path.find_last_of("/\\");
    return lowercased(slash == std::string_view::npos ? path : path.substr(slash + 1));
}

std::string extensionLower(std::string_view path) {
    const std::string name = fileNameLower(path);
    const std::size_t dot = name.find_last_of('.');
    return dot == std::string::npos ? std::string{} : name.substr(dot + 1);
}

bool contains(const std::set<std::string>& names, std::string_view name) {
    return names.find(std::string(name)) != names.end();
}

std::uint32_t readLittleEndian32(const std::uint8_t* data, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(data[offset]) |
           (static_cast<std::uint32_t>(data[offset + 1]) << 8U) |
           (static_cast<std::uint32_t>(data[offset + 2]) << 16U) |
           (static_cast<std::uint32_t>(data[offset + 3]) << 24U);
}

} // namespace

GameDataCategory classifyGameDataPath(std::string_view relativePath) {
    // Extension checks are intentionally allocation-free at the API boundary;
    // the helper copies only the short file name, never file contents.
    const std::string extension = extensionLower(relativePath);
    if (extension == "exe" || extension == "dll") {
        return GameDataCategory::ExecutableOrLibrary;
    }
    if (extension == "big") {
        return GameDataCategory::BigArchive;
    }
    if (extension == "bix") {
        return GameDataCategory::BixIndex;
    }
    if (extension == "pck") {
        return GameDataCategory::WwisePackage;
    }
    if (extension == "bik" || extension == "bk2" || extension == "mov" || extension == "mp4") {
        return GameDataCategory::Video;
    }
    if (extension == "ini" || extension == "xml" || extension == "cfg" ||
        extension == "config" || extension == "json" || extension == "txt" ||
        extension == "vdf" || extension == "dat" || extension == "rdb") {
        return GameDataCategory::Config;
    }
    return GameDataCategory::Other;
}

std::string_view gameDataCategoryName(GameDataCategory category) noexcept {
    switch (category) {
    case GameDataCategory::ExecutableOrLibrary: return "EXE/DLL";
    case GameDataCategory::BigArchive: return "BIG archives";
    case GameDataCategory::BixIndex: return "BIX indexes";
    case GameDataCategory::WwisePackage: return "Wwise PCK";
    case GameDataCategory::Video: return "Video";
    case GameDataCategory::Config: return "Config/data";
    case GameDataCategory::Other: return "Other";
    case GameDataCategory::Count: return "Unknown";
    }
    return "Unknown";
}

std::string_view gameEditionName(GameEdition edition) noexcept {
    switch (edition) {
    case GameEdition::Unknown: return "Unknown";
    case GameEdition::Original2012: return "Sleeping Dogs (2012)";
    case GameEdition::DefinitiveEdition: return "Sleeping Dogs: Definitive Edition";
    case GameEdition::MixedOrIncomplete: return "Mixed or incomplete";
    }
    return "Unknown";
}

GameDataSummary summarizeGameData(const std::vector<GameDataFile>& files) {
    GameDataSummary summary;
    summary.totalFiles = files.size();

    std::set<std::string> names;
    bool hasLanguagePackage = false;
    bool hasGermanMarker = false;
    for (const GameDataFile& file : files) {
        summary.totalSizeBytes += file.sizeBytes;
        const GameDataCategory category = classifyGameDataPath(file.relativePath);
        CategorySummary& categorySummary = summary.categories[static_cast<std::size_t>(category)];
        ++categorySummary.fileCount;
        categorySummary.sizeBytes += file.sizeBytes;

        const std::string name = fileNameLower(file.relativePath);
        names.insert(name);
        if (extensionLower(file.relativePath) == "pck" && name != "sfx.pck") {
            hasLanguagePackage = true;
            summary.languagePackages.push_back(file.relativePath);
        }
        const std::string lowerPath = lowercased(file.relativePath);
        if (lowerPath.find("german") != std::string::npos ||
            lowerPath.find("deutsch") != std::string::npos ||
            lowerPath.find("de-de") != std::string::npos ||
            lowerPath.find("_de.") != std::string::npos ||
            lowerPath.find("/de/") != std::string::npos) {
            hasGermanMarker = true;
        }
        if (file.sizeBytes == 0 && (category == GameDataCategory::BigArchive ||
                                    category == GameDataCategory::BixIndex ||
                                    category == GameDataCategory::WwisePackage)) {
            summary.warnings.push_back("Zero-byte core file: " + file.relativePath);
        }
    }

    summary.largestFiles = files;
    std::sort(summary.largestFiles.begin(), summary.largestFiles.end(),
              [](const GameDataFile& left, const GameDataFile& right) {
                  return left.sizeBytes > right.sizeBytes;
              });
    if (summary.largestFiles.size() > 10) {
        summary.largestFiles.resize(10);
    }

    const bool definitiveExecutable = contains(names, "sdhdship.exe");
    const bool originalExecutable = contains(names, "hkship.exe");
    // AnimationNIS and the HD texture archives also exist in the 2012
    // original, so they must not be treated as Definitive Edition markers.
    const bool definitiveMarkers = definitiveExecutable || contains(names, "gamehd2.big");
    const bool originalMarkers = originalExecutable || contains(names, "seekfreeboot.big");

    if (definitiveMarkers && originalMarkers) {
        summary.edition = GameEdition::MixedOrIncomplete;
        summary.warnings.push_back("Markers for both the 2012 and Definitive editions were found.");
    } else if (definitiveMarkers) {
        summary.edition = GameEdition::DefinitiveEdition;
    } else if (originalMarkers) {
        summary.edition = GameEdition::Original2012;
    }

    const std::vector<std::string> commonCore = {
        "game.big", "game.bix", "global.big", "global.bix",
        "characters.big", "characters.bix", "animation.big", "animation.bix",
        "ui.big", "ui.bix", "vehicles.big", "vehicles.bix", "sfx.pck",
    };
    for (const std::string& required : commonCore) {
        if (!contains(names, required)) {
            summary.missingCoreFiles.push_back(required);
        }
    }
    if (summary.edition == GameEdition::DefinitiveEdition) {
        const std::vector<std::string> definitiveCore = {
            "sdhdship.exe", "gamehd.big", "gamehd.bix", "gamehd2.big", "gamehd2.bix",
            "charactershd.big", "charactershd.bix", "animationnis.big", "animationnis.bix",
            "prefabdata.big", "prefabdata.bix",
        };
        for (const std::string& required : definitiveCore) {
            if (!contains(names, required)) {
                summary.missingCoreFiles.push_back(required);
            }
        }
    } else if (summary.edition == GameEdition::Original2012) {
        const std::vector<std::string> originalCore = {
            "hkship.exe", "animationnis.big", "animationnis.bix",
        };
        for (const std::string& required : originalCore) {
            if (!contains(names, required)) {
                summary.missingCoreFiles.push_back(required);
            }
        }
        // SeekFreeBoot is publicly listed for the original, but the exact
        // German Steam manifest filenames still need verification from the
        // user's diagnostic report, so absence is a warning, not a hard
        // missing-core claim.
        if (!contains(names, "seekfreeboot.big") || !contains(names, "seekfreeboot.bix")) {
            summary.warnings.push_back(
                "SeekFreeBoot.big/.bix not both found; this original-archive pair is "
                "heuristic/optional until verified against the German Steam install.");
        }
        summary.notes.push_back(
            "Definitive-only archives such as GameHD2 are not expected for the 2012 original.");
        summary.notes.push_back(
            "GameHD/CharactersHD, if present, are treated as optional High Resolution "
            "Texture Pack archives for the original, not Definitive Edition markers.");
        summary.notes.push_back(
            "PrefabData is not required for the 2012 original; its presence is recorded "
            "as optional/heuristic only.");
    } else if (!definitiveExecutable && !originalExecutable) {
        summary.missingCoreFiles.push_back("sdhdship.exe or hkship.exe");
        summary.warnings.push_back("No known Sleeping Dogs PC executable was found.");
    }

    if (!hasLanguagePackage) {
        if (summary.edition == GameEdition::Original2012) {
            summary.missingCoreFiles.push_back(
                "language .pck under Data/Audio/HK (exact German package name to verify)");
        } else if (summary.edition == GameEdition::DefinitiveEdition) {
            summary.missingCoreFiles.push_back(
                "language .pck under data/Audio/SD2 (for example English(US).pck)");
        } else {
            summary.missingCoreFiles.push_back("language .pck (exact name depends on edition/language)");
        }
    }
    summary.germanVersionLikely =
        summary.edition == GameEdition::Original2012 && hasGermanMarker;
    if (summary.germanVersionLikely) {
        summary.notes.push_back(
            "German original-version marker found in a file/path name; exact language "
            "package naming still needs diagnostic-report verification.");
    }
    for (const std::string_view optionalName : {
             "seekfreeboot.big", "seekfreeboot.bix", "gamehd.big", "gamehd.bix",
             "charactershd.big", "charactershd.bix", "prefabdata.big", "prefabdata.bix"}) {
        if (contains(names, optionalName)) {
            summary.optionalFilesPresent.emplace_back(optionalName);
        }
    }

    // Every BIG payload should have a paired BIX index with the same stem.
    for (const std::string& name : names) {
        if (name.size() > 4 && name.ends_with(".big")) {
            const std::string indexName = name.substr(0, name.size() - 4) + ".bix";
            if (!contains(names, indexName)) {
                summary.warnings.push_back("BIG without paired BIX: " + name);
            }
        }
        if (name.size() > 4 && name.ends_with(".bix")) {
            const std::string archiveName = name.substr(0, name.size() - 4) + ".big";
            if (!contains(names, archiveName)) {
                summary.warnings.push_back("BIX without paired BIG: " + name);
            }
        }
    }

    std::sort(summary.missingCoreFiles.begin(), summary.missingCoreFiles.end());
    summary.missingCoreFiles.erase(
        std::unique(summary.missingCoreFiles.begin(), summary.missingCoreFiles.end()),
        summary.missingCoreFiles.end());
    std::sort(summary.languagePackages.begin(), summary.languagePackages.end());
    std::sort(summary.optionalFilesPresent.begin(), summary.optionalFilesPresent.end());
    std::sort(summary.notes.begin(), summary.notes.end());
    summary.notes.erase(std::unique(summary.notes.begin(), summary.notes.end()),
                        summary.notes.end());
    std::sort(summary.warnings.begin(), summary.warnings.end());
    summary.warnings.erase(std::unique(summary.warnings.begin(), summary.warnings.end()),
                           summary.warnings.end());
    return summary;
}

BixHeaderInfo parseBixHeader(const std::uint8_t* data,
                             std::size_t dataSize,
                             std::uint64_t actualFileSize) {
    BixHeaderInfo info;
    if (data == nullptr || dataSize < bixHeaderSize) {
        info.error = "Header sample is smaller than the verified 144-byte BIX header.";
        return info;
    }
    if (actualFileSize < bixHeaderSize) {
        info.error = "BIX file is smaller than the verified 144-byte header.";
        return info;
    }

    constexpr std::array<std::uint8_t, 4> magic{168, 64, 92, 44};
    if (!std::equal(magic.begin(), magic.end(), data)) {
        info.error = "BIX magic bytes do not match the verified value.";
        return info;
    }

    info.declaredLengthMinus16 = readLittleEndian32(data, 4);
    const std::uint32_t repeatedLength = readLittleEndian32(data, 8);
    info.entryCount = readLittleEndian32(data, bixEntryCountOffset);
    info.entriesOffsetRaw =
        readLittleEndian32(data, bixEntriesOffsetFieldOffset);
    // The entries-offset value is relative to its own field position.
    // Only the verified layout is accepted: 92 + 52 = 144. Any other
    // value is rejected instead of guessing a directory position that
    // could point outside the sample/file.
    info.directoryOffset = static_cast<std::uint64_t>(bixEntriesOffsetFieldOffset) +
                           info.entriesOffsetRaw;
    info.minimumFileSize = info.directoryOffset +
                           static_cast<std::uint64_t>(info.entryCount) * bixEntrySize;

    const auto readName = [data](std::size_t begin, std::size_t end) {
        std::string name;
        for (std::size_t offset = begin; offset < end && data[offset] != 0; ++offset) {
            const unsigned char character = data[offset];
            name.push_back(character >= 32 && character < 127
                               ? static_cast<char>(character)
                               : '?');
        }
        return name;
    };
    info.archiveName = readName(bixArchiveNameOffset,
                                bixArchiveNameOffset + bixArchiveNameSize);
    info.debugName = readName(bixDebugNameOffset,
                              bixDebugNameOffset + bixArchiveNameSize);
    if (info.archiveName.empty()) {
        info.archiveName = info.debugName;
    }

    if (info.declaredLengthMinus16 != repeatedLength) {
        info.error = "The two BIX length fields differ.";
        return info;
    }
    if (actualFileSize < 16 ||
        static_cast<std::uint64_t>(info.declaredLengthMinus16) != actualFileSize - 16) {
        info.error = "Declared BIX length does not match the actual file size.";
        return info;
    }
    if (info.directoryOffset != bixHeaderSize) {
        info.error = "Unsupported BIX entries offset; expected the verified "
                     "144-byte header layout.";
        return info;
    }
    if (actualFileSize < info.minimumFileSize) {
        info.error = "BIX file is too small for its declared entry count.";
        return info;
    }

    info.valid = true;
    return info;
}

BixDirectoryInfo parseBixDirectory(const std::uint8_t* data,
                                   std::size_t dataSize,
                                   std::uint64_t actualBixFileSize,
                                   std::optional<std::uint64_t> pairedBigFileSize,
                                   std::size_t maxEntriesToReturn) {
    BixDirectoryInfo info;
    info.header = parseBixHeader(data, dataSize, actualBixFileSize);
    if (!info.header.valid) {
        info.error = info.header.error;
        return info;
    }

    const std::uint64_t entryCount = info.header.entryCount;
    info.directoryOffset = info.header.directoryOffset;
    info.directoryBytes = entryCount * static_cast<std::uint64_t>(bixEntrySize);
    const std::uint64_t directoryEnd =
        info.directoryOffset + info.directoryBytes;
    if (directoryEnd > actualBixFileSize) {
        info.error = "BIX directory extends beyond the actual file size.";
        return info;
    }
    info.trailingBytes = actualBixFileSize - directoryEnd;
    if (info.trailingBytes != 0) {
        info.warnings.push_back(
            "BIX has trailing bytes after the directory; their meaning is unknown.");
    }

    const std::size_t availableDirectoryBytes =
        dataSize > info.directoryOffset
            ? dataSize - static_cast<std::size_t>(info.directoryOffset)
            : 0;
    const std::uint64_t completeEntriesInSample =
        availableDirectoryBytes / bixEntrySize;
    const std::uint64_t entriesToParse = std::min(entryCount, completeEntriesInSample);
    info.parsedEntryCount = static_cast<std::size_t>(entriesToParse);
    if (entriesToParse < entryCount) {
        info.warnings.push_back(
            "Byte sample contains only a prefix of the BIX directory.");
    }

    const std::size_t entriesToStore = static_cast<std::size_t>(
        std::min<std::uint64_t>(entriesToParse, maxEntriesToReturn));
    info.entryListTruncated = entriesToParse > entriesToStore;
    info.entries.reserve(entriesToStore);

    std::set<std::uint32_t> seenHashes;
    for (std::uint64_t index = 0; index < entriesToParse; ++index) {
        const std::size_t offset = static_cast<std::size_t>(info.directoryOffset) +
            static_cast<std::size_t>(index) * bixEntrySize;
        BixDirectoryEntry entry;
        for (std::size_t word = 0; word < entry.rawWords.size(); ++word) {
            entry.rawWords[word] = readLittleEndian32(data, offset + word * 4);
        }
        entry.hash = entry.rawWords[0];
        entry.payloadOffsetWords = entry.rawWords[1];
        entry.payloadOffsetBytes =
            static_cast<std::uint64_t>(entry.payloadOffsetWords) * 4ULL;
        entry.loadOffset = entry.rawWords[2];
        entry.compressedLength = entry.rawWords[3];
        entry.compressedLengthBytes = entry.compressedLength;
        entry.compressedExtra = entry.rawWords[4];
        entry.decompressedLength = entry.rawWords[5];
        if (entry.compressedLengthBytes > 0) {
            // Nominal stored region is compressed+extra at the payload
            // offset. A variable prefix precedes the QCMP magic inside
            // it; loadOffset is only the logical perm/temp split in the
            // decompressed buffer and must not be counted as stored
            // bytes (false outside-BIG warnings / short reads otherwise).
            entry.prefixLengthBytes = 0;
            entry.qcmpOffsetBytes = entry.payloadOffsetBytes;
            entry.qcmpLengthBytes = entry.compressedLengthBytes + entry.compressedExtra;
            entry.storedLengthBytes = entry.qcmpLengthBytes;
        } else {
            entry.prefixLengthBytes = 0;
            entry.qcmpOffsetBytes = entry.payloadOffsetBytes;
            entry.qcmpLengthBytes = 0;
            entry.storedLengthBytes = entry.decompressedLength;
        }

        if (entry.compressedLengthBytes == 0) {
            ++info.zeroCompressedLengthEntries;
        }
        if (entry.decompressedLength == 0) {
            ++info.zeroDecompressedLengthEntries;
        }
        if (!seenHashes.insert(entry.hash).second) {
            ++info.duplicateHashEntries;
        }

        if (pairedBigFileSize.has_value()) {
            const std::uint64_t bigSize = *pairedBigFileSize;
            entry.payloadRangeWithinBig =
                entry.payloadOffsetBytes <= bigSize &&
                entry.storedLengthBytes <= bigSize - entry.payloadOffsetBytes;
            if (!entry.payloadRangeWithinBig) {
                ++info.entriesOutsideBig;
            }
        }

        if (index < entriesToStore) {
            info.entries.push_back(entry);
        }
    }

    if (info.entriesOutsideBig != 0) {
        info.warnings.push_back(
            "Some stored payload ranges (compressed+extra at the payload offset) "
            "fall outside the paired BIG file.");
    }
    if (info.duplicateHashEntries != 0) {
        info.warnings.push_back("Duplicate BIX hash values were found.");
    }

    info.valid = true;
    return info;
}

BigEntryLayout bigEntryLayout(const BixDirectoryEntry& entry) noexcept {
    BigEntryLayout layout;
    layout.entryOffsetBytes = entry.payloadOffsetBytes;
    layout.prefixOffsetBytes = entry.payloadOffsetBytes;
    layout.prefixLengthBytes = entry.prefixLengthBytes;
    layout.qcmpOffsetBytes = entry.qcmpOffsetBytes;
    layout.qcmpLengthBytes = entry.qcmpLengthBytes;
    layout.qcmpReadLengthBytes = entry.qcmpLengthBytes;
    layout.storedLengthBytes = entry.storedLengthBytes;
    layout.compressed = entry.compressedLengthBytes > 0;
    return layout;
}

BigEntryLayout resolveBigEntryLayout(const BixDirectoryEntry& entry,
                                     std::uint64_t qcmpMagicOffsetInEntry,
                                     std::uint64_t bigFileSize) noexcept {
    BigEntryLayout layout = bigEntryLayout(entry);
    if (!layout.compressed) {
        return layout;
    }
    layout.prefixLengthBytes = qcmpMagicOffsetInEntry;
    layout.qcmpOffsetBytes = entry.payloadOffsetBytes + qcmpMagicOffsetInEntry;
    layout.storedLengthBytes = qcmpMagicOffsetInEntry + layout.qcmpLengthBytes;
    layout.qcmpReadLengthBytes =
        layout.qcmpOffsetBytes < bigFileSize
            ? std::min(layout.qcmpLengthBytes, bigFileSize - layout.qcmpOffsetBytes)
            : 0;
    return layout;
}

} // namespace sdie

extern "C" {

int sdie_game_data_category(const char* relativePath) {
    if (relativePath == nullptr) {
        return static_cast<int>(sdie::GameDataCategory::Other);
    }
    return static_cast<int>(sdie::classifyGameDataPath(relativePath));
}

} // extern "C"

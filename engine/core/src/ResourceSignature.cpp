#include "sdie/ResourceSignature.hpp"

#include <algorithm>
#include <cstring>

namespace sdie {
namespace {

bool startsWith(const std::uint8_t* data, std::size_t dataSize, std::string_view magic) noexcept {
    return data != nullptr && dataSize >= magic.size() &&
           std::memcmp(data, magic.data(), magic.size()) == 0;
}

std::uint32_t readLe32(const std::uint8_t* data) noexcept {
    return static_cast<std::uint32_t>(data[0]) |
           (static_cast<std::uint32_t>(data[1]) << 8) |
           (static_cast<std::uint32_t>(data[2]) << 16) |
           (static_cast<std::uint32_t>(data[3]) << 24);
}

// Skips a UTF-8 BOM and ASCII whitespace for text-format detection.
std::size_t textStart(const std::uint8_t* data, std::size_t dataSize) noexcept {
    std::size_t index = 0;
    if (dataSize >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF) {
        index = 3;
    }
    while (index < dataSize &&
           (data[index] == ' ' || data[index] == '\t' || data[index] == '\r' ||
            data[index] == '\n')) {
        ++index;
    }
    return index;
}

bool looksLikeText(const std::uint8_t* data, std::size_t dataSize) noexcept {
    if (data == nullptr || dataSize == 0) {
        return false;
    }
    const std::size_t sample = std::min<std::size_t>(dataSize, 512);
    std::size_t printable = 0;
    for (std::size_t index = 0; index < sample; ++index) {
        const std::uint8_t byte = data[index];
        if (byte == 0) {
            return false;
        }
        if (byte == '\t' || byte == '\r' || byte == '\n' ||
            (byte >= 0x20 && byte < 0x7F) || byte >= 0x80) {
            ++printable;
        }
    }
    return printable * 100 >= sample * 95;
}

} // namespace

std::string_view resourceKindName(ResourceKind kind) noexcept {
    switch (kind) {
        case ResourceKind::DdsTexture: return "DDS texture";
        case ResourceKind::PngImage: return "PNG image";
        case ResourceKind::JpegImage: return "JPEG image";
        case ResourceKind::XmlText: return "XML/text";
        case ResourceKind::JsonText: return "JSON text";
        case ResourceKind::PlainText: return "Plain text";
        case ResourceKind::BinkVideo: return "Bink video";
        case ResourceKind::RiffWaveAudio: return "RIFF/WAVE audio";
        case ResourceKind::WwiseSoundBank: return "Wwise sound bank (BKHD)";
        case ResourceKind::WwisePackage: return "Wwise package (AKPK)";
        case ResourceKind::Unknown: return "Unknown";
    }
    return "Unknown";
}

std::optional<DdsInfo> parseDdsHeader(const std::uint8_t* data, std::size_t dataSize) {
    if (!startsWith(data, dataSize, "DDS ") || dataSize < 8) {
        return std::nullopt;
    }
    DdsInfo info;
    info.headerSize = readLe32(data + 4);
    if (info.headerSize != 124) {
        return std::nullopt;
    }
    info.valid = true;
    auto field = [&](std::size_t offset) -> std::uint32_t {
        return dataSize >= offset + 4 ? readLe32(data + offset) : 0;
    };
    info.flags = field(8);
    info.height = field(12);
    info.width = field(16);
    info.pitchOrLinearSize = field(20);
    info.depth = field(24);
    info.mipMapCount = field(28);
    // DDS_PIXELFORMAT starts at offset 76 (size, flags, FourCC, bit count).
    info.pixelFormatFlags = field(80);
    if (dataSize >= 88) {
        info.fourCc.assign(reinterpret_cast<const char*>(data + 84), 4);
        // Keep the report printable even for uncompressed RGB formats.
        for (char& character : info.fourCc) {
            if (character < 0x20 || character >= 0x7F) {
                character = '.';
            }
        }
    }
    info.rgbBitCount = field(88);
    info.caps = field(108);
    if (info.fourCc == "DX10" && dataSize >= 148) {
        info.hasDx10Header = true;
        info.dxgiFormat = field(128);
        info.dx10ResourceDimension = field(132);
        info.dx10ArraySize = field(140);
    }
    return info;
}

ResourceClassification classifyResource(const std::uint8_t* data, std::size_t dataSize) {
    ResourceClassification result;
    if (data == nullptr || dataSize == 0) {
        return result;
    }
    if (auto dds = parseDdsHeader(data, dataSize)) {
        result.kind = ResourceKind::DdsTexture;
        result.dds = *dds;
        return result;
    }
    static constexpr std::uint8_t pngMagic[] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    if (dataSize >= sizeof(pngMagic) &&
        std::memcmp(data, pngMagic, sizeof(pngMagic)) == 0) {
        result.kind = ResourceKind::PngImage;
        return result;
    }
    if (dataSize >= 3 && data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF) {
        result.kind = ResourceKind::JpegImage;
        return result;
    }
    if (startsWith(data, dataSize, "BIK") && dataSize >= 4 &&
        data[3] >= 'a' && data[3] <= 'z') {
        result.kind = ResourceKind::BinkVideo;
        return result;
    }
    if (startsWith(data, dataSize, "BKHD")) {
        result.kind = ResourceKind::WwiseSoundBank;
        return result;
    }
    if (startsWith(data, dataSize, "AKPK")) {
        result.kind = ResourceKind::WwisePackage;
        return result;
    }
    if (dataSize >= 12 && startsWith(data, dataSize, "RIFF") &&
        std::memcmp(data + 8, "WAVE", 4) == 0) {
        result.kind = ResourceKind::RiffWaveAudio;
        return result;
    }

    const std::size_t start = textStart(data, dataSize);
    if (start < dataSize && looksLikeText(data, dataSize)) {
        if (data[start] == '<') {
            result.kind = ResourceKind::XmlText;
        } else if (data[start] == '{' || data[start] == '[') {
            result.kind = ResourceKind::JsonText;
        } else {
            result.kind = ResourceKind::PlainText;
        }
    }
    return result;
}

std::optional<EmbeddedImage> findEmbeddedImage(const std::uint8_t* data,
                                               std::size_t dataSize) {
    if (data == nullptr || dataSize < 3) {
        return std::nullopt;
    }
    static constexpr std::uint8_t pngMagic[] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    for (std::size_t offset = 0; offset < dataSize; ++offset) {
        const std::size_t remaining = dataSize - offset;
        if (remaining >= 128 && startsWith(data + offset, remaining, "DDS ")) {
            if (auto dds = parseDdsHeader(data + offset, remaining);
                dds && dds->width >= 4 && dds->height >= 4 &&
                dds->width <= 16384 && dds->height <= 16384) {
                return EmbeddedImage{ResourceKind::DdsTexture, offset, *dds};
            }
        }
        if (remaining >= 24 &&
            std::memcmp(data + offset, pngMagic, sizeof(pngMagic)) == 0 &&
            readLe32(data + offset + 8) == 13 &&
            std::memcmp(data + offset + 12, "IHDR", 4) == 0) {
            const std::uint32_t width =
                (static_cast<std::uint32_t>(data[offset + 16]) << 24) |
                (static_cast<std::uint32_t>(data[offset + 17]) << 16) |
                (static_cast<std::uint32_t>(data[offset + 18]) << 8) |
                static_cast<std::uint32_t>(data[offset + 19]);
            const std::uint32_t height =
                (static_cast<std::uint32_t>(data[offset + 20]) << 24) |
                (static_cast<std::uint32_t>(data[offset + 21]) << 16) |
                (static_cast<std::uint32_t>(data[offset + 22]) << 8) |
                static_cast<std::uint32_t>(data[offset + 23]);
            if (width >= 4 && height >= 4 && width <= 16384 && height <= 16384) {
                return EmbeddedImage{ResourceKind::PngImage, offset, std::nullopt};
            }
        }
        if (remaining >= 4 && data[offset] == 0xFF && data[offset + 1] == 0xD8 &&
            data[offset + 2] == 0xFF && data[offset + 3] != 0x00 &&
            data[offset + 3] != 0xFF) {
            return EmbeddedImage{ResourceKind::JpegImage, offset, std::nullopt};
        }
    }
    return std::nullopt;
}

ChunkHeaderInfo parseChunkHeader(const std::uint8_t* data,
                                 std::size_t dataSize) noexcept {
    ChunkHeaderInfo info;
    if (data == nullptr || dataSize < 16) {
        return info;
    }
    info.present = true;
    info.typeId = readLe32(data);
    info.declaredSize1 = readLe32(data + 4);
    info.declaredSize2 = readLe32(data + 8);
    info.fourthWord = readLe32(data + 12);
    info.sizesWithinPayload =
        info.declaredSize1 <= dataSize && info.declaredSize2 <= dataSize;
    return info;
}

} // namespace sdie

extern "C" {

const char* sdie_resource_kind_name(int kind) {
    if (kind < 0 || kind > static_cast<int>(sdie::ResourceKind::WwisePackage)) {
        return "Unknown";
    }
    return sdie::resourceKindName(static_cast<sdie::ResourceKind>(kind)).data();
}

int sdie_classify_resource(const std::uint8_t* data,
                           std::size_t dataSize,
                           std::uint32_t* ddsWidth,
                           std::uint32_t* ddsHeight,
                           std::uint32_t* ddsMipMapCount,
                           char* fourCcBuffer,
                           std::size_t fourCcBufferCapacity,
                           std::int64_t* dxgiFormat) {
    const sdie::ResourceClassification classification =
        sdie::classifyResource(data, dataSize);
    if (ddsWidth != nullptr) {
        *ddsWidth = classification.dds ? classification.dds->width : 0;
    }
    if (ddsHeight != nullptr) {
        *ddsHeight = classification.dds ? classification.dds->height : 0;
    }
    if (ddsMipMapCount != nullptr) {
        *ddsMipMapCount = classification.dds ? classification.dds->mipMapCount : 0;
    }
    if (fourCcBuffer != nullptr && fourCcBufferCapacity > 0) {
        const std::string fourCc = classification.dds ? classification.dds->fourCc : "";
        const std::size_t count = std::min(fourCc.size(), fourCcBufferCapacity - 1);
        std::memcpy(fourCcBuffer, fourCc.data(), count);
        fourCcBuffer[count] = '\0';
    }
    if (dxgiFormat != nullptr) {
        *dxgiFormat = (classification.dds && classification.dds->hasDx10Header)
                          ? static_cast<std::int64_t>(classification.dds->dxgiFormat)
                          : -1;
    }
    return static_cast<int>(classification.kind);
}

} // extern "C"


extern "C" {

int sdie_find_embedded_image(
    const std::uint8_t* data,
    std::size_t dataSize,
    std::size_t* offset,
    std::uint32_t* ddsWidth,
    std::uint32_t* ddsHeight,
    std::uint32_t* ddsMipMapCount,
    char* fourCcBuffer,
    std::size_t fourCcBufferCapacity,
    std::int64_t* dxgiFormat) {
    const auto found = sdie::findEmbeddedImage(data, dataSize);
    if (!found) {
        if (offset != nullptr) *offset = 0;
        return static_cast<int>(sdie::ResourceKind::Unknown);
    }
    if (offset != nullptr) *offset = found->offset;
    if (ddsWidth != nullptr) *ddsWidth = found->dds ? found->dds->width : 0;
    if (ddsHeight != nullptr) *ddsHeight = found->dds ? found->dds->height : 0;
    if (ddsMipMapCount != nullptr) {
        *ddsMipMapCount = found->dds ? found->dds->mipMapCount : 0;
    }
    if (fourCcBuffer != nullptr && fourCcBufferCapacity > 0) {
        const std::string fourCc = found->dds ? found->dds->fourCc : "";
        const std::size_t count = std::min(fourCc.size(), fourCcBufferCapacity - 1);
        std::memcpy(fourCcBuffer, fourCc.data(), count);
        fourCcBuffer[count] = '\0';
    }
    if (dxgiFormat != nullptr) {
        *dxgiFormat = (found->dds && found->dds->hasDx10Header)
                          ? static_cast<std::int64_t>(found->dds->dxgiFormat)
                          : -1;
    }
    return static_cast<int>(found->kind);
}

int sdie_parse_chunk_header(
    const std::uint8_t* data,
    std::size_t dataSize,
    std::uint32_t* typeId,
    std::uint32_t* declaredSize1,
    std::uint32_t* declaredSize2,
    std::uint32_t* fourthWord,
    int* sizesWithinPayload) {
    const sdie::ChunkHeaderInfo info = sdie::parseChunkHeader(data, dataSize);
    if (typeId != nullptr) *typeId = info.typeId;
    if (declaredSize1 != nullptr) *declaredSize1 = info.declaredSize1;
    if (declaredSize2 != nullptr) *declaredSize2 = info.declaredSize2;
    if (fourthWord != nullptr) *fourthWord = info.fourthWord;
    if (sizesWithinPayload != nullptr) {
        *sizesWithinPayload = info.sizesWithinPayload ? 1 : 0;
    }
    return info.present ? 1 : 0;
}

} // extern "C"

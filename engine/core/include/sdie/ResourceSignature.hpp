#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace sdie {

// Conservative magic-byte classification of a decompressed (or raw) archive
// payload. A match only identifies the container signature; it does not
// prove the payload is complete, decodable or renderable.
enum class ResourceKind : std::uint8_t {
    Unknown = 0,
    DdsTexture,
    PngImage,
    JpegImage,
    XmlText,
    JsonText,
    PlainText,
    BinkVideo,
    RiffWaveAudio,
    WwiseSoundBank,
    WwisePackage,
};

[[nodiscard]] std::string_view resourceKindName(ResourceKind kind) noexcept;

// DDS header metadata (DirectDraw Surface). Only fields that are present in
// the supplied bytes are filled; `valid` requires the "DDS " magic and the
// documented 124-byte header-size field.
struct DdsInfo {
    bool valid = false;
    std::uint32_t headerSize = 0;
    std::uint32_t flags = 0;
    std::uint32_t height = 0;
    std::uint32_t width = 0;
    std::uint32_t pitchOrLinearSize = 0;
    std::uint32_t depth = 0;
    std::uint32_t mipMapCount = 0;
    std::uint32_t pixelFormatFlags = 0;
    std::string fourCc;
    std::uint32_t rgbBitCount = 0;
    std::uint32_t caps = 0;
    bool hasDx10Header = false;
    std::uint32_t dxgiFormat = 0;
    std::uint32_t dx10ResourceDimension = 0;
    std::uint32_t dx10ArraySize = 0;
};

[[nodiscard]] std::optional<DdsInfo> parseDdsHeader(const std::uint8_t* data,
                                                    std::size_t dataSize);

struct ResourceClassification {
    ResourceKind kind = ResourceKind::Unknown;
    std::optional<DdsInfo> dds;
};

[[nodiscard]] ResourceClassification classifyResource(const std::uint8_t* data,
                                                      std::size_t dataSize);

} // namespace sdie

extern "C" {

// Narrow C bridge for Swift. Returns the ResourceKind value. When the
// payload is DDS, the optional out-parameters receive header metadata
// (fourCcBuffer receives a NUL-terminated FourCC such as "DXT1"/"DX10").
// dxgiFormat is -1 when no DX10 extension header is present.
int sdie_classify_resource(
    const std::uint8_t* data,
    std::size_t dataSize,
    std::uint32_t* ddsWidth,
    std::uint32_t* ddsHeight,
    std::uint32_t* ddsMipMapCount,
    char* fourCcBuffer,
    std::size_t fourCcBufferCapacity,
    std::int64_t* dxgiFormat);

const char* sdie_resource_kind_name(int kind);

} // extern "C"

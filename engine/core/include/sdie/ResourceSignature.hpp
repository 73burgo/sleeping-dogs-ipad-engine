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

struct EmbeddedImage {
    ResourceKind kind = ResourceKind::Unknown;
    std::size_t offset = 0;
    std::optional<DdsInfo> dds;
};

// Finds a validated DDS/PNG/JPEG signature at any offset, not only at the
// start of a resource. DDS candidates need a documented header, plausible
// dimensions and enough remaining bytes for the header; PNG candidates need
// an IHDR chunk and JPEG candidates need a following marker segment.
[[nodiscard]] std::optional<EmbeddedImage> findEmbeddedImage(
    const std::uint8_t* data, std::size_t dataSize);

// First 16 bytes observed at the start of uncompressed BIG entries in
// Burhan's diagnostic report: a little-endian type/chunk ID followed by two
// declared size-like fields and a fourth word. Only the observed fields are
// exposed; their exact engine semantics are not claimed.
struct ChunkHeaderInfo {
    bool present = false;
    std::uint32_t typeId = 0;
    std::uint32_t declaredSize1 = 0;
    std::uint32_t declaredSize2 = 0;
    std::uint32_t fourthWord = 0;
    bool sizesWithinPayload = false;
};

[[nodiscard]] ChunkHeaderInfo parseChunkHeader(const std::uint8_t* data,
                                               std::size_t dataSize) noexcept;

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

// Returns the ResourceKind value, or Unknown. `offset` receives the byte
// offset of the validated embedded image. DDS metadata is filled as in
// sdie_classify_resource.
int sdie_find_embedded_image(
    const std::uint8_t* data,
    std::size_t dataSize,
    std::size_t* offset,
    std::uint32_t* ddsWidth,
    std::uint32_t* ddsHeight,
    std::uint32_t* ddsMipMapCount,
    char* fourCcBuffer,
    std::size_t fourCcBufferCapacity,
    std::int64_t* dxgiFormat);

// Returns 1 when at least 16 bytes are present. Out-parameters may be null.
int sdie_parse_chunk_header(
    const std::uint8_t* data,
    std::size_t dataSize,
    std::uint32_t* typeId,
    std::uint32_t* declaredSize1,
    std::uint32_t* declaredSize2,
    std::uint32_t* fourthWord,
    int* sizesWithinPayload);

} // extern "C"

#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "sdie/SceneChunk.hpp"
namespace sdie {
// Sleeping Dogs perm/temp resource parsing. Verified 2026-12-23 against
// Burhan's real Global.big / SeekFreeBoot.big: perm and temp are SEPARATE
// BIX entries. The whole decompressed perm entry is perm data (16-byte
// chunk headers, 7-word resource header, 36-byte name, type fields); the
// paired temp entry starts with a 16-byte 0x5E73CDD7 header and holds the
// BC texture payloads at absolute descriptor offsets. Pairing rule:
// max(vn[12] + vn[13]) over a perm entry's texture descriptors equals the
// temp entry's decompressed size. There is no loadOffset split.
struct PermTextureVariant {
    int score = 0;
    std::string interpretation;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::vector<std::uint8_t> rgba;
};
struct PermTexture {
    std::uint32_t resourceId = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::int32_t formatCode = 0; // 0=RGBA32, 1=DXT1, 2=DXT3, 3=DXT5
    std::string name;
    int validationScore = 0; // 0..100, <50 treated as noise/invalid
    std::string interpretation;
    std::vector<std::uint8_t> rgba;
    // Raw stored BC blocks including the mip chain (formatCode
    // 1=DXT1/BC1, 2=DXT3/BC2, 3=DXT5/BC3; empty for RGBA32).
    // The renderer uploads these natively to Metal instead of the
    // CPU-decoded RGBA: 4-8x less GPU memory (bigger texture pool,
    // fewer evictions) and the original mip chain instead of a
    // regenerated one (sharper ground/facades at grazing angles).
    std::vector<std::uint8_t> bcBlocks;
    // Best alternative decodings (including the chosen one), best first.
    std::vector<PermTextureVariant> variants;
};
struct PermVertex {
    std::array<float, 3> position{};
    std::array<float, 2> uv{};
    std::array<float, 3> normal{};
};
struct MaterialSlotInfo {
    std::uint32_t slotType = 0;
    std::uint32_t textureId = 0;
    std::uint32_t materialId = 0;
};
struct PermMesh {
    std::string name;
    std::uint32_t resourceId = 0; // MeshInfo id, scene refs point here
    std::uint32_t materialId = 0;
    std::uint32_t diffuseTextureId = 0;
    std::int32_t textureIndex = -1; // index into PermTempResult::textures
    std::vector<PermVertex> vertices;
    std::vector<std::uint32_t> indices;
    // Skinning (verified 24.12.2026 on WEI_HEAD / 18K body): the
    // field-19 stream is stride 8 = 4 u8 palette bone indices + 4 u8
    // weights (sum 255); palette bone names come from the entry's
    // BonePalette chunk (0x982456DB, 64-byte name slots). Empty for
    // rigid meshes. skinData holds 8 bytes per vertex when present.
    std::vector<std::string> paletteBoneNames;
    std::vector<std::uint8_t> skinData;
    std::array<float, 3> boundsMin{};
    std::array<float, 3> boundsMax{};
};
struct PermTempResult {
    bool success = false;
    std::size_t permSize = 0;
    std::size_t tempSize = 0;
    // max(vn[12] + vn[13]) over texture descriptors: the decompressed
    // size of the paired temp entry (0 when the perm has no textures).
    std::size_t tempRequiredSize = 0;
    bool tempPaired = false;
    std::size_t chunkCount = 0;
    std::size_t textureDescriptors = 0;
    std::size_t materialChunks = 0;
    std::size_t streamChunks = 0;
    std::size_t meshInfoChunks = 0;
    std::size_t skeletonChunks = 0;
    std::vector<PermTexture> textures;
    std::vector<PermMesh> meshes;
    std::vector<SceneData> scenes;
    std::vector<MaterialSlotInfo> materialSlots;
    std::size_t diffuseMappedMeshes = 0;
    std::vector<std::string> errors;
    std::string summary;
};
struct PermTempLimits {
    // Hard caps keep the scan fast; decoding itself is now direct.
    std::size_t maxTextures = 24;
    std::size_t maxMeshes = 24;
    std::size_t maxVertices = 80000;
    std::size_t maxIndices = 240000;
    std::uint32_t maxTextureDimension = 2048;
};
// Higher is more useful as a visible city/prop diffuse texture.
[[nodiscard]] int textureNameScore(const std::string& name);
// True when a decompressed entry is a temp payload (0x5E73CDD7 header).
[[nodiscard]] bool isTempPayload(const std::uint8_t* data, std::size_t dataSize);
// max(vn[12] + vn[13]) over the perm entry's texture descriptors, or 0.
// Used to pair a perm entry with its separate temp entry by size.
[[nodiscard]] std::size_t permTempRequiredSize(const std::uint8_t* perm,
                                               std::size_t permSize);
[[nodiscard]] PermTempResult parsePermTempPair(const std::uint8_t* perm,
                                               std::size_t permSize,
                                               const std::uint8_t* temp,
                                               std::size_t tempSize,
                                               const PermTempLimits& limits = {});
// Serializes textures/meshes/stats into a compact little-endian blob for the
// Swift bridge. Layout documented in PermTemp.cpp.
[[nodiscard]] std::vector<std::uint8_t> serializePermTemp(const PermTempResult& result);
} // namespace sdie
extern "C" {
// Returns 1 when a blob was produced (even if it only carries diagnostics).
// Call with output=nullptr to query the blob size.
std::size_t sdie_perm_temp_required_size(const std::uint8_t* perm,
                                         std::size_t permSize);
int sdie_parse_perm_temp(const std::uint8_t* perm, std::size_t permSize,
                         const std::uint8_t* temp, std::size_t tempSize,
                         std::uint8_t* output, std::size_t outputCapacity,
                         std::size_t* outputSize,
                         char* summaryBuffer, std::size_t summaryCapacity);
// Same with explicit extraction limits (0 = default). Scene entries and
// their ref-target entries need far more meshes/textures than the
// diagnostic default of 24.
int sdie_parse_perm_temp_limits(const std::uint8_t* perm, std::size_t permSize,
                                const std::uint8_t* temp, std::size_t tempSize,
                                std::size_t maxTextures, std::size_t maxMeshes,
                                std::size_t maxVertices, std::size_t maxIndices,
                                std::uint8_t* output, std::size_t outputCapacity,
                                std::size_t* outputSize,
                                char* summaryBuffer, std::size_t summaryCapacity);
}

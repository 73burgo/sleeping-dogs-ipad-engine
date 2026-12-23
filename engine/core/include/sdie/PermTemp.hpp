#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace sdie {
// Sleeping Dogs perm/temp resource parsing, implemented independently from
// publicly documented format facts. The decompressed BIG entry is one buffer:
// [0, permSize) is perm data, [permSize, end) is temp data. Perm contains
// 16-byte chunk headers (type, size1, size2, fourth), a 7-word resource
// header and a 36-byte name before type-specific fields.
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
    std::int32_t formatCode = 0; // 1=DXT1, 2=DXT3, 3=DXT5
    std::string name;
    int validationScore = 0; // 0..100, <50 treated as noise/invalid
    std::string interpretation;
    std::vector<std::uint8_t> rgba;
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
    std::uint32_t materialId = 0;
    std::uint32_t diffuseTextureId = 0;
    std::int32_t textureIndex = -1; // index into PermTempResult::textures
    std::vector<PermVertex> vertices;
    std::vector<std::uint32_t> indices;
    std::array<float, 3> boundsMin{};
    std::array<float, 3> boundsMax{};
};
struct PermTempResult {
    bool success = false;
    std::size_t permSize = 0;
    std::size_t tempSize = 0;
    std::size_t chunkCount = 0;
    std::size_t textureDescriptors = 0;
    std::size_t materialChunks = 0;
    std::size_t streamChunks = 0;
    std::size_t meshInfoChunks = 0;
    std::size_t skeletonChunks = 0;
    std::vector<PermTexture> textures;
    std::vector<PermMesh> meshes;
    std::vector<MaterialSlotInfo> materialSlots;
    std::size_t diffuseMappedMeshes = 0;
    std::vector<std::string> errors;
    std::string summary;
};
struct PermTempLimits {
    // Hard caps: 1.1.0 hung on device because one entry could decode
    // 64 textures x hundreds of full-size transform hypotheses.
    std::size_t maxTextures = 16;
    std::size_t maxMeshes = 24;
    std::size_t maxVertices = 80000;
    std::size_t maxIndices = 240000;
    std::uint32_t maxTextureDimension = 1024;
};
// Higher is more useful as a visible city/prop diffuse texture.
[[nodiscard]] int textureNameScore(const std::string& name);
[[nodiscard]] PermTempResult parsePermTemp(const std::uint8_t* data,
                                           std::size_t dataSize,
                                           std::size_t permSize,
                                           const PermTempLimits& limits = {});
// Serializes textures/meshes/stats into a compact little-endian blob for the
// Swift bridge. Layout documented in PermTemp.cpp.
[[nodiscard]] std::vector<std::uint8_t> serializePermTemp(const PermTempResult& result);
} // namespace sdie
extern "C" {
// Returns 1 when a blob was produced (even if it only carries diagnostics).
// Call with output=nullptr to query the blob size.
int sdie_parse_perm_temp(const std::uint8_t* data, std::size_t dataSize,
                         std::size_t permSize,
                         std::uint8_t* output, std::size_t outputCapacity,
                         std::size_t* outputSize,
                         char* summaryBuffer, std::size_t summaryCapacity);
}

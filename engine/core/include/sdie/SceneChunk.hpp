#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace sdie {
// Scene chunk 0x7480E00B: original world placement (verified 2026-12-24
// on Game.big NP_NIGHTMARKET_04 entries 1496/2033, see CELL-REPORT).
// Layout relative to chunk start (80-byte header incl. resource header):
//   +80 u16 counts R refs, I instances, C2 extra, C3 palette
//   +88 five section offsets; refs=off0+104, instances=off1+92,
//       boxes=off2+96
//   +112 world bbox 6xf32, +192 tint palette 32B*(C3-1)
//   refs 112B: model id @+12, name @+32 (36B)
//   instances 80B: id, w1, w2, w3(i32), 4x4 matrix @+16
//       (row-vector convention, translation = m[12..14],
//        game axes x/y = ground plane, z = up)
//   boxes 48B/instance: local bbox min @0, max @16 (instance 0 = root,
//       box = world bbox)
//   refIndex = (instanceOffset + w3 - refsStart + 28) / 112
// Size formula 192+32(C3-1)+112R-16+80I+48I+112*C2 (965/970 scenes).
struct SceneRef {
    std::uint32_t modelId = 0;
    std::string name;
};
struct SceneInstance {
    std::uint32_t id = 0;
    std::uint32_t w1 = 0;
    std::uint32_t w2 = 0; // 0=prop, 15=geo/merged, others rare
    std::int32_t refIndex = -1;
    std::array<float, 16> matrix{};
    std::array<float, 6> box{}; // local min xyz, max xyz
};
struct SceneData {
    std::string name;
    std::uint32_t resourceId = 0;
    std::array<float, 6> worldBBox{};
    std::vector<SceneRef> refs;
    std::vector<SceneInstance> instances;
    bool sizeFormulaOk = false;
};
// Parses every 0x7480E00B chunk in a decompressed perm entry.
[[nodiscard]] std::vector<SceneData> parseSceneChunks(
    const std::uint8_t* perm, std::size_t permSize);
} // namespace sdie

#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <unordered_set>
#include <vector>
#include "sdie/WorldStreaming.hpp"
namespace sdie {
// Full city catalog (1.9.0): metadata for every scene cell in
// Game.big (970 scenes / 463 names / 346,882 instances, verified
// offline 24.12.2026) plus the global MeshInfo-id -> entry and
// texture-id -> entry indexes. The catalog pass decodes each perm
// entry once and keeps only this metadata; scene instances, meshes
// and textures are decoded on demand when the player approaches a
// cell and evicted again when it is far away, so the whole city is
// traversable without holding ~60k meshes / 37k textures resident.
struct CatalogScene {
    std::string name;
    std::uint32_t resourceId = 0;
    int entryIndex = -1;
    std::array<float, 6> worldBBox{};
    std::uint32_t instanceCount = 0;
    std::vector<std::uint32_t> refModelIds;
    // __NIGHT/__FESTIVAL variant whose base scene exists. The C
    // bridge cannot carry scene names, so the caller (Swift, which
    // has the catalog names) sets this flag; planEntryStreaming
    // also derives it from `name` when names are present. Without
    // it the bridge path activated variants and double-placed
    // props while starving real cells.
    bool variantOfBase = false;
};
struct CatalogEntry {
    std::vector<CatalogScene> scenes;
    std::vector<std::uint32_t> meshIds;
    std::vector<std::uint32_t> textureIds;
    // Texture id + name pairs (minimap/HUD lookup by name).
    std::vector<std::pair<std::uint32_t, std::string>> textureNames;
};
// Chunk-walks one decompressed perm entry and collects catalog
// metadata (scene cells without instances, MeshInfo ids, texture
// descriptor ids). Temp payloads and truncated tails yield an
// empty/partial result, never an error.
[[nodiscard]] CatalogEntry parseCatalogEntry(const std::uint8_t* perm,
                                             std::size_t permSize,
                                             int entryIndex);
// Serializes a CatalogEntry for the Swift bridge. Layout: u32 magic
// 'SDCT', u32 sceneCount, u32 meshIdCount, u32 textureIdCount; per
// scene u32 nameLength + name bytes, u32 resourceId, i32 entryIndex,
// 6xf32 bbox, u32 instanceCount, u32 refCount, refCount u32 ids;
// then mesh ids, then texture ids, then u32 namedTextureCount and
// per texture u32 id + u32 nameLength + name bytes. Little-endian.
[[nodiscard]] std::vector<std::uint8_t> serializeCatalogEntry(
    const CatalogEntry& entry);

struct EntryStreamingBudget {
    StreamingBudget scenes{};       // active-cell planner (1.8.0)
    float prefetchRadius = 470.0F;  // decode entries ahead of arrival
    float evictRadius = 660.0F;     // keep resident until this far
    int maxResidentEntries = 280;   // decoded-entry residency cap
    int maxLoadsPerPlan = 44;       // decode queue slice per replan
};
struct EntryStreamingPlan {
    // LOD per catalog scene (0 near, 1 medium, 2 far, 3 culled).
    std::vector<LevelOfDetail> lod;
    // Entries to decode now, nearest scene first (capped).
    std::vector<int> loadEntries;
    // Resident entries no longer needed within the evict radius.
    std::vector<int> unloadEntries;
    // All entries the active+prefetch cells reference.
    std::vector<int> neededEntries;
    int activeScenes = 0;
    int activeInstances = 0;
};
// Plans seamless city streaming: active cells from the 1.8.0 scene
// planner, entry loads for every cell inside the prefetch radius
// (scene entry + ref-target entries via meshEntryById), evictions
// for resident entries beyond the evict radius. `wasActive` is the
// previous plan's per-scene state (hysteresis), `residentEntries`
// the currently decoded Game.big entries.
[[nodiscard]] EntryStreamingPlan planEntryStreaming(
    const std::vector<CatalogScene>& catalog,
    const std::unordered_map<std::uint32_t, int>& meshEntryById,
    const std::vector<bool>& wasActive,
    const std::unordered_set<int>& residentEntries,
    float playerX, float playerY,
    const EntryStreamingBudget& budget = {});
} // namespace sdie
extern "C" {
// Catalog blob for one perm entry; call with output=nullptr to query
// the required size. Returns 1 when a blob was produced.
int sdie_parse_catalog_entry(const std::uint8_t* perm, std::size_t permSize,
                             int entryIndex, std::uint8_t* output,
                             std::size_t outputCapacity,
                             std::size_t* outputSize);
// Entry streaming plan over flattened catalog arrays. Scene i:
// entry sceneEntries[i], bbox sceneBBoxes[6i..6i+5], instances
// sceneInstanceCounts[i], refs refModelIds[refOffsets[i]..+1).
// meshEntryById is passed as parallel sorted arrays meshIds /
// meshEntries. sceneIsVariant[i] marks __NIGHT/__FESTIVAL scenes
// whose base scene exists (names do not cross the bridge).
// residentEntries lists decoded entries. Outputs:
// lodOut[sceneCount] (0..3), loadOut/unloadOut entry indexes with
// counts in *loadCount/*unloadCount (buffers sized by the caller;
// maxLoadsPerPlan bounds loads, residentCount bounds unloads).
// Returns the active scene count, or -1 on invalid input.
int sdie_plan_entry_streaming(
    const int* sceneEntries, const float* sceneBBoxes,
    const int* sceneInstanceCounts, const int* refOffsets,
    const std::uint32_t* refModelIds, int sceneCount,
    const std::uint32_t* meshIds, const int* meshEntries, int meshIdCount,
    const std::uint8_t* wasActive, const std::uint8_t* sceneIsVariant,
    const int* residentEntries,
    int residentCount, float playerX, float playerY,
    std::uint8_t* lodOut, int* loadOut, int* loadCount,
    int* unloadOut, int* unloadCount);
}

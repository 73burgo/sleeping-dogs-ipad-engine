#pragma once

#include <cstddef>
#include <vector>

namespace sdie {

struct CellCoord {
    int x = 0;
    int z = 0;

    [[nodiscard]] bool operator==(const CellCoord& other) const noexcept = default;
};

struct CellCoordHash {
    [[nodiscard]] std::size_t operator()(CellCoord coord) const noexcept;
};

enum class LevelOfDetail {
    Near,
    Medium,
    Far,
    Culled,
};

class WorldStreaming {
public:
    explicit WorldStreaming(float cellSize = 36.0F, int radius = 2) noexcept;

    [[nodiscard]] float cellSize() const noexcept;
    [[nodiscard]] int radius() const noexcept;

    [[nodiscard]] CellCoord cellForPosition(float worldX, float worldZ) const noexcept;
    [[nodiscard]] float cellCenterX(CellCoord coord) const noexcept;
    [[nodiscard]] float cellCenterZ(CellCoord coord) const noexcept;
    [[nodiscard]] std::vector<CellCoord> cellsInRadius(CellCoord center) const;
    [[nodiscard]] float distanceToCellCenter(CellCoord coord, float worldX, float worldZ) const noexcept;
    [[nodiscard]] LevelOfDetail lodForDistance(float distance) const noexcept;
    [[nodiscard]] LevelOfDetail lodForCell(CellCoord coord, float worldX, float worldZ) const noexcept;

private:
    float cellSize_;
    int radius_;
};

// --- City scene streaming (1.8.0) -------------------------------------
// Scenes are the original 0x7480E00B placement chunks: 970 scenes /
// 463 names over a ~4.4 x 4.7 km city, bboxes overlap heavily
// (median 489x435 m), so streaming is by bbox distance to the player
// with hysteresis, not by a regular grid. Budgets target M4 60 fps:
// the Night Market slice alone measured 988 instances / 250k tris
// after culling on device at 60 fps; the planner caps the active set
// well below what would double that.
struct SceneCell {
    int entryIndex = -1;
    // Game axes: x/y ground plane, z up. min xyz, max xyz.
    float bbox[6] = {};
    int instanceCount = 0;
    int refCount = 0;
};

struct StreamingBudget {
    // 2.3.0 density restore: the 2.2 caps (10 scenes / 14k
    // instances / 220 m) plus the renderer's 480k-index budget
    // kept only ~5% of the placed city (offline simulation at all
    // six district spawns: 370-568 of 4.8-10.6k instances), which
    // Burhan saw as empty grey slabs and lines. The renderer now
    // GPU-instances every placed instance with distance-ring LOD
    // and sector frustum culling (~0.8-1.3M tris in frustum at the
    // spawns), so the planner only bounds residency, not density.
    float loadRadius = 340.0F;    // bbox distance: start loading
    float unloadRadius = 440.0F;  // hysteresis: unload beyond this
    float nearRadius = 180.0F;    // full detail
    float mediumRadius = 300.0F;  // skip small props
    int maxActiveScenes = 28;
    int maxActiveInstances = 70000;
};

struct ScenePlanEntry {
    int cellIndex = -1;
    LevelOfDetail lod = LevelOfDetail::Culled;
    float bboxDistance = 0.0F;
    bool load = false;    // became active with this plan
    bool unload = false;  // was active, no longer is
};

struct StreamingPlan {
    std::vector<ScenePlanEntry> entries;  // one per input cell
    int activeScenes = 0;
    int activeInstances = 0;
};

// Distance from a ground-plane point to a scene bbox (0 inside).
[[nodiscard]] float sceneBBoxDistance(const SceneCell& cell,
                                      float playerX, float playerY) noexcept;

// Plans the active scene set around the player. `wasActive[i]` is the
// previous plan's state per cell (hysteresis input). Nearest scenes
// win the budget; a scene that does not fit stays Culled even inside
// the load radius.
[[nodiscard]] StreamingPlan planSceneStreaming(
    const std::vector<SceneCell>& cells,
    const std::vector<bool>& wasActive,
    float playerX, float playerY,
    const StreamingBudget& budget = {});

} // namespace sdie

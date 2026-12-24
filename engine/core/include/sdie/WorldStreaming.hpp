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
    float loadRadius = 220.0F;    // bbox distance: start loading
    float unloadRadius = 300.0F;  // hysteresis: unload beyond this
    float nearRadius = 110.0F;    // full detail
    float mediumRadius = 200.0F;  // skip small props
    int maxActiveScenes = 10;
    int maxActiveInstances = 14000;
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

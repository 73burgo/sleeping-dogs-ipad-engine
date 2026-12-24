#include "sdie/WorldStreaming.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace sdie {

std::size_t CellCoordHash::operator()(CellCoord coord) const noexcept {
    const auto x = static_cast<std::uint64_t>(static_cast<std::uint32_t>(coord.x));
    const auto z = static_cast<std::uint64_t>(static_cast<std::uint32_t>(coord.z));
    std::uint64_t value = (x << 32U) ^ z;
    value ^= value >> 33U;
    value *= 0xff51afd7ed558ccdULL;
    value ^= value >> 33U;
    return static_cast<std::size_t>(value);
}

WorldStreaming::WorldStreaming(float cellSize, int radius) noexcept
    : cellSize_(std::max(cellSize, 1.0F)),
      radius_(std::max(radius, 0)) {}

float WorldStreaming::cellSize() const noexcept {
    return cellSize_;
}

int WorldStreaming::radius() const noexcept {
    return radius_;
}

CellCoord WorldStreaming::cellForPosition(float worldX, float worldZ) const noexcept {
    return {
        static_cast<int>(std::floor((worldX + cellSize_ * 0.5F) / cellSize_)),
        static_cast<int>(std::floor((worldZ + cellSize_ * 0.5F) / cellSize_)),
    };
}

float WorldStreaming::cellCenterX(CellCoord coord) const noexcept {
    return static_cast<float>(coord.x) * cellSize_;
}

float WorldStreaming::cellCenterZ(CellCoord coord) const noexcept {
    return static_cast<float>(coord.z) * cellSize_;
}

std::vector<CellCoord> WorldStreaming::cellsInRadius(CellCoord center) const {
    std::vector<CellCoord> cells;
    const int diameter = radius_ * 2 + 1;
    cells.reserve(static_cast<std::size_t>(diameter * diameter));
    for (int z = center.z - radius_; z <= center.z + radius_; ++z) {
        for (int x = center.x - radius_; x <= center.x + radius_; ++x) {
            cells.push_back({x, z});
        }
    }
    return cells;
}

float WorldStreaming::distanceToCellCenter(CellCoord coord, float worldX, float worldZ) const noexcept {
    const float dx = cellCenterX(coord) - worldX;
    const float dz = cellCenterZ(coord) - worldZ;
    return std::sqrt(dx * dx + dz * dz);
}

LevelOfDetail WorldStreaming::lodForDistance(float distance) const noexcept {
    if (distance <= cellSize_ * 1.2F) {
        return LevelOfDetail::Near;
    }
    if (distance <= cellSize_ * 2.2F) {
        return LevelOfDetail::Medium;
    }
    if (distance <= cellSize_ * 3.2F) {
        return LevelOfDetail::Far;
    }
    return LevelOfDetail::Culled;
}

LevelOfDetail WorldStreaming::lodForCell(CellCoord coord, float worldX, float worldZ) const noexcept {
    return lodForDistance(distanceToCellCenter(coord, worldX, worldZ));
}


float sceneBBoxDistance(const SceneCell& cell, float playerX,
                        float playerY) noexcept {
    // A non-finite bbox/player position must never sort as
    // "nearest": NaN distances made the planner comparator
    // violate strict weak ordering (undefined sort) and a NaN
    // bbox compared as wanted everywhere.
    if (!std::isfinite(playerX) || !std::isfinite(playerY) ||
        !std::isfinite(cell.bbox[0]) || !std::isfinite(cell.bbox[1]) ||
        !std::isfinite(cell.bbox[3]) || !std::isfinite(cell.bbox[4])) {
        return std::numeric_limits<float>::max();
    }
    const float dx = std::max({cell.bbox[0] - playerX, 0.0F,
                               playerX - cell.bbox[3]});
    const float dy = std::max({cell.bbox[1] - playerY, 0.0F,
                               playerY - cell.bbox[4]});
    return std::sqrt(dx * dx + dy * dy);
}

namespace {
// Sanitised budget: negative/NaN caps or radii from a caller must
// degrade to "load nothing / no hysteresis", never to UB or to a
// planner that activates everything.
StreamingBudget sanitiseBudget(const StreamingBudget& budget) noexcept {
    StreamingBudget out = budget;
    auto radius = [](float value, float fallback) {
        return std::isfinite(value) ? std::max(value, 0.0F) : fallback;
    };
    out.loadRadius = radius(budget.loadRadius, 0.0F);
    out.unloadRadius = std::max(radius(budget.unloadRadius, out.loadRadius),
                                out.loadRadius);
    out.nearRadius = radius(budget.nearRadius, 0.0F);
    out.mediumRadius = std::max(radius(budget.mediumRadius, out.nearRadius),
                                out.nearRadius);
    out.maxActiveScenes = std::max(budget.maxActiveScenes, 0);
    out.maxActiveInstances = std::max(budget.maxActiveInstances, 0);
    return out;
}

float bboxArea(const SceneCell& cell) noexcept {
    const float width = cell.bbox[3] - cell.bbox[0];
    const float height = cell.bbox[4] - cell.bbox[1];
    if (!std::isfinite(width) || !std::isfinite(height) ||
        width < 0.0F || height < 0.0F) {
        return std::numeric_limits<float>::max();
    }
    return width * height;
}
} // namespace

StreamingPlan planSceneStreaming(const std::vector<SceneCell>& cells,
                                 const std::vector<bool>& wasActive,
                                 float playerX, float playerY,
                                 const StreamingBudget& budget) {
    const StreamingBudget clean = sanitiseBudget(budget);
    StreamingPlan plan;
    plan.entries.resize(cells.size());
    std::vector<int> order(cells.size());
    for (std::size_t i = 0; i < cells.size(); ++i) {
        order[i] = static_cast<int>(i);
        plan.entries[i].cellIndex = static_cast<int>(i);
        plan.entries[i].bboxDistance =
            sceneBBoxDistance(cells[i], playerX, playerY);
    }
    // Nearest first. Ties are the norm (hundreds of overlapping
    // bboxes contain the player, distance 0): the old tie-break
    // "most instances first" let huge regional shells eat the
    // 28-scene / 70k-instance budget and culled the small detail
    // scene Wei stands in (the empty-city picture). Local cells
    // (small bbox area) win ties now; instance count and index
    // only make the order deterministic.
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        const auto ua = static_cast<std::size_t>(a);
        const auto ub = static_cast<std::size_t>(b);
        const float da = plan.entries[ua].bboxDistance;
        const float db = plan.entries[ub].bboxDistance;
        if (da != db) return da < db;
        const float areaA = bboxArea(cells[ua]);
        const float areaB = bboxArea(cells[ub]);
        if (areaA != areaB) return areaA < areaB;
        if (cells[ua].instanceCount != cells[ub].instanceCount) {
            return cells[ua].instanceCount > cells[ub].instanceCount;
        }
        return a < b;
    });
    for (int index : order) {
        const auto i = static_cast<std::size_t>(index);
        auto& entry = plan.entries[i];
        const bool was = i < wasActive.size() && wasActive[i];
        const float radius = was ? clean.unloadRadius : clean.loadRadius;
        // Sentinel bboxes (+-100000 in the original data) would be
        // "inside" everywhere; they are never streamable cells.
        // Inverted/non-finite bboxes are not cells either.
        const bool sentinel = cells[i].bbox[3] - cells[i].bbox[0] > 10000.0F ||
                              cells[i].bbox[4] - cells[i].bbox[1] > 10000.0F ||
                              cells[i].bbox[3] < cells[i].bbox[0] ||
                              cells[i].bbox[4] < cells[i].bbox[1] ||
                              entry.bboxDistance ==
                                  std::numeric_limits<float>::max();
        const bool wanted = !sentinel && entry.bboxDistance <= radius;
        const int instances = std::max(cells[i].instanceCount, 0);
        // The nearest wanted scene (in particular the cell Wei
        // stands in, bbox distance 0) always activates even if
        // it alone exceeds the instance budget; culling it left
        // a hole in the ground under the player. The scene cap
        // itself is still honoured (maxActiveScenes == 0 loads
        // nothing), and the instance budget bounds every
        // additional scene.
        const bool fits = plan.activeScenes < clean.maxActiveScenes &&
            (plan.activeScenes == 0 ||
             plan.activeInstances + instances <=
                 clean.maxActiveInstances);
        if (wanted && fits) {
            entry.lod = entry.bboxDistance <= clean.nearRadius
                ? LevelOfDetail::Near
                : entry.bboxDistance <= clean.mediumRadius
                    ? LevelOfDetail::Medium
                    : LevelOfDetail::Far;
            entry.load = !was;
            plan.activeScenes += 1;
            plan.activeInstances += instances;
        } else {
            entry.lod = LevelOfDetail::Culled;
            entry.unload = was;
        }
    }
    return plan;
}

} // namespace sdie

// C bridge for the Swift renderer: bboxes = 6 floats per scene
// (min xyz, max xyz, game axes), instanceCounts/wasActive per scene.
// Writes lod per scene (0 near, 1 medium, 2 far, 3 culled) and
// returns the active scene count, or -1 on bad input.
extern "C" int sdie_plan_scene_streaming(
    const float* bboxes, const int* instanceCounts,
    const unsigned char* wasActive, int sceneCount,
    float playerX, float playerY, unsigned char* outLod) {
    if (bboxes == nullptr || instanceCounts == nullptr ||
        wasActive == nullptr || outLod == nullptr || sceneCount < 0) {
        return -1;
    }
    std::vector<sdie::SceneCell> cells(static_cast<std::size_t>(sceneCount));
    std::vector<bool> was(static_cast<std::size_t>(sceneCount));
    for (int i = 0; i < sceneCount; ++i) {
        const auto u = static_cast<std::size_t>(i);
        for (int k = 0; k < 6; ++k) {
            cells[u].bbox[k] = bboxes[u * 6 + static_cast<std::size_t>(k)];
        }
        cells[u].instanceCount = instanceCounts[i];
        was[u] = wasActive[i] != 0;
    }
    const auto plan = sdie::planSceneStreaming(cells, was, playerX, playerY);
    for (int i = 0; i < sceneCount; ++i) {
        outLod[i] = static_cast<unsigned char>(
            plan.entries[static_cast<std::size_t>(i)].lod);
    }
    return plan.activeScenes;
}

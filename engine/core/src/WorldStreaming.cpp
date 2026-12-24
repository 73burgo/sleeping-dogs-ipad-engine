#include "sdie/WorldStreaming.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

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
    const float dx = std::max({cell.bbox[0] - playerX, 0.0F,
                               playerX - cell.bbox[3]});
    const float dy = std::max({cell.bbox[1] - playerY, 0.0F,
                               playerY - cell.bbox[4]});
    return std::sqrt(dx * dx + dy * dy);
}

StreamingPlan planSceneStreaming(const std::vector<SceneCell>& cells,
                                 const std::vector<bool>& wasActive,
                                 float playerX, float playerY,
                                 const StreamingBudget& budget) {
    StreamingPlan plan;
    plan.entries.resize(cells.size());
    std::vector<int> order(cells.size());
    for (std::size_t i = 0; i < cells.size(); ++i) {
        order[i] = static_cast<int>(i);
        plan.entries[i].cellIndex = static_cast<int>(i);
        plan.entries[i].bboxDistance =
            sceneBBoxDistance(cells[i], playerX, playerY);
    }
    // Nearest first; ties (overlapping city bboxes are the norm)
    // go to the scene with more instances, so tiny/global layers
    // cannot starve the district cell out of the budget.
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        const float da = plan.entries[static_cast<std::size_t>(a)].bboxDistance;
        const float db = plan.entries[static_cast<std::size_t>(b)].bboxDistance;
        if (da != db) return da < db;
        return cells[static_cast<std::size_t>(a)].instanceCount >
               cells[static_cast<std::size_t>(b)].instanceCount;
    });
    for (int index : order) {
        const auto i = static_cast<std::size_t>(index);
        auto& entry = plan.entries[i];
        const bool was = i < wasActive.size() && wasActive[i];
        const float radius = was ? budget.unloadRadius : budget.loadRadius;
        // Sentinel bboxes (+-100000 in the original data) would be
        // "inside" everywhere; they are never streamable cells.
        const bool sentinel = cells[i].bbox[3] - cells[i].bbox[0] > 10000.0F ||
                              cells[i].bbox[4] - cells[i].bbox[1] > 10000.0F;
        const bool wanted = !sentinel && entry.bboxDistance <= radius;
        // The nearest wanted scene (in particular the cell Wei
        // stands in, bbox distance 0) always activates even if
        // it alone exceeds the instance budget; culling it left
        // a hole in the ground under the player. The budget
        // bounds every additional scene.
        const bool fits = plan.activeScenes == 0 ||
            (plan.activeScenes < budget.maxActiveScenes &&
             plan.activeInstances + cells[i].instanceCount <=
                 budget.maxActiveInstances);
        if (wanted && fits) {
            entry.lod = entry.bboxDistance <= budget.nearRadius
                ? LevelOfDetail::Near
                : entry.bboxDistance <= budget.mediumRadius
                    ? LevelOfDetail::Medium
                    : LevelOfDetail::Far;
            entry.load = !was;
            plan.activeScenes += 1;
            plan.activeInstances += cells[i].instanceCount;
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

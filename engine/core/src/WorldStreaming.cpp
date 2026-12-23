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

} // namespace sdie

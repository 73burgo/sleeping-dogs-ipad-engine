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

} // namespace sdie

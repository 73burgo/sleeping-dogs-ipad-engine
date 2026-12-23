#include "sdie/DynamicResolution.hpp"
#include "sdie/EngineInfo.hpp"
#include "sdie/FrameStats.hpp"
#include "sdie/Math.hpp"
#include "sdie/WorldStreaming.hpp"

#include <cmath>
#include <iostream>
#include <string_view>

namespace {

bool nearlyEqual(double left, double right, double epsilon = 0.0001) {
    return std::abs(left - right) <= epsilon;
}

bool check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        return false;
    }
    return true;
}

} // namespace

int main() {
    bool passed = true;

    passed &= check(!sdie::engineName().empty(), "engine name is present");
    passed &= check(sdie::engineVersion() == "0.3.0", "engine version is 0.3.0");
    passed &= check(std::string_view(sdie_engine_name()) == sdie::engineName(), "C bridge returns engine name");

    sdie::FrameStats stats;
    passed &= check(stats.sampleCount() == 0, "frame stats start empty");
    passed &= check(nearlyEqual(stats.averageFramesPerSecond(), 0.0), "empty FPS is zero");

    stats.addFrame(16.6667);
    stats.addFrame(16.6667);
    stats.addFrame(33.3333);
    stats.addFrame(-1.0);
    stats.addFrame(0.0);

    passed &= check(stats.sampleCount() == 3, "invalid frame times are ignored");
    passed &= check(nearlyEqual(stats.averageFrameTimeMilliseconds(), 22.2222, 0.001), "average frame time");
    passed &= check(nearlyEqual(stats.averageFramesPerSecond(), 45.0, 0.01), "average FPS");
    passed &= check(nearlyEqual(stats.worstFrameTimeMilliseconds(), 33.3333), "worst frame time");
    passed &= check(nearlyEqual(stats.onePercentLowFramesPerSecond(), 30.0, 0.01), "1% low FPS");

    stats.reset();
    passed &= check(stats.sampleCount() == 0, "frame stats reset");

    const sdie::Vec3 normalized = sdie::normalize({3.0F, 0.0F, 4.0F});
    passed &= check(nearlyEqual(sdie::length(normalized), 1.0), "vector normalization");
    passed &= check(nearlyEqual(sdie::dot({1.0F, 2.0F, 3.0F}, {4.0F, 5.0F, 6.0F}), 32.0), "vector dot product");

    const sdie::Mat4 translated = sdie::Mat4::translation({2.0F, 3.0F, 4.0F});
    const sdie::Vec3 translatedPoint = translated.transformPoint({1.0F, 1.0F, 1.0F});
    passed &= check(nearlyEqual(translatedPoint.x, 3.0) &&
                    nearlyEqual(translatedPoint.y, 4.0) &&
                    nearlyEqual(translatedPoint.z, 5.0), "matrix translation");

    const sdie::Mat4 view = sdie::Mat4::lookAt({0.0F, 0.0F, 5.0F}, {0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F});
    const sdie::Vec3 viewedOrigin = view.transformPoint({0.0F, 0.0F, 0.0F});
    passed &= check(nearlyEqual(viewedOrigin.x, 0.0) &&
                    nearlyEqual(viewedOrigin.y, 0.0) &&
                    nearlyEqual(viewedOrigin.z, -5.0), "look-at camera transform");

    sdie::DynamicResolutionController resolution;
    bool resolutionChanged = false;
    for (int frame = 0; frame < 60; ++frame) {
        resolutionChanged = resolution.addFrameTime(25.0F) || resolutionChanged;
    }
    passed &= check(resolutionChanged, "dynamic resolution reacts to slow frames");
    passed &= check(resolution.scale() < 1.0F && resolution.scale() >= 0.55F,
                    "dynamic resolution scale stays in range");
    resolution.reset();
    passed &= check(nearlyEqual(resolution.scale(), 1.0), "dynamic resolution reset");

    const sdie::WorldStreaming streaming(36.0F, 2);
    passed &= check(streaming.cellForPosition(0.0F, 0.0F) == sdie::CellCoord{0, 0},
                    "origin belongs to central cell");
    passed &= check(streaming.cellForPosition(17.9F, -17.9F) == sdie::CellCoord{0, 0},
                    "central cell extends to half cell size");
    passed &= check(streaming.cellForPosition(18.0F, -18.1F) == sdie::CellCoord{1, -1},
                    "cell lookup handles positive and negative boundaries");
    passed &= check(streaming.cellForPosition(-54.1F, 54.1F) == sdie::CellCoord{-2, 2},
                    "cell lookup handles distant positions");
    passed &= check(nearlyEqual(streaming.cellCenterX({2, -1}), 72.0), "cell center x");
    passed &= check(nearlyEqual(streaming.cellCenterZ({2, -1}), -36.0), "cell center z");

    const std::vector<sdie::CellCoord> cells = streaming.cellsInRadius({3, -2});
    passed &= check(cells.size() == 25, "radius two streams twenty-five cells");
    passed &= check(cells.front() == sdie::CellCoord{1, -4}, "streaming radius starts at minimum corner");
    passed &= check(cells.back() == sdie::CellCoord{5, 0}, "streaming radius ends at maximum corner");
    passed &= check(streaming.lodForDistance(0.0F) == sdie::LevelOfDetail::Near, "near LOD selection");
    passed &= check(streaming.lodForDistance(60.0F) == sdie::LevelOfDetail::Medium, "medium LOD selection");
    passed &= check(streaming.lodForDistance(100.0F) == sdie::LevelOfDetail::Far, "far LOD selection");
    passed &= check(streaming.lodForDistance(140.0F) == sdie::LevelOfDetail::Culled, "culled LOD selection");
    passed &= check(streaming.lodForCell({2, 2}, 0.0F, 0.0F) == sdie::LevelOfDetail::Far,
                    "corner cell uses far LOD");
    passed &= check(sdie::CellCoordHash{}({1, 2}) != sdie::CellCoordHash{}({2, 1}),
                    "cell hash distinguishes axis order");

    if (!passed) {
        return 1;
    }

    std::cout << "All engine core tests passed.\n";
    return 0;
}

#include "sdie/DynamicResolution.hpp"
#include "sdie/EngineInfo.hpp"
#include "sdie/FrameStats.hpp"
#include "sdie/Math.hpp"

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
    passed &= check(sdie::engineVersion() == "0.2.0", "engine version is 0.2.0");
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

    if (!passed) {
        return 1;
    }

    std::cout << "All engine core tests passed.\n";
    return 0;
}

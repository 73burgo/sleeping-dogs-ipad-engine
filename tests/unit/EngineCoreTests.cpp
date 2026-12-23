#include "sdie/EngineInfo.hpp"
#include "sdie/FrameStats.hpp"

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
    passed &= check(sdie::engineVersion() == "0.1.0", "engine version is 0.1.0");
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

    if (!passed) {
        return 1;
    }

    std::cout << "All engine core tests passed.\n";
    return 0;
}

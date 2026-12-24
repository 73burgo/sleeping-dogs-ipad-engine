#pragma once

// Honest frame-time statistics (FINAL RESET): a bare average
// FPS hides hitches -- 59 FPS average can still contain a
// 100 ms stall every second. Reports must carry the frame
// time distribution: average, p95, 1% low and worst, plus how
// many frames missed the 60 FPS budget (16.67 ms). "60 FPS"
// may only be claimed from these numbers on device, never
// from the governor target alone.

#include <array>
#include <cstddef>

namespace sdie {

class FrameStats {
public:
    static constexpr std::size_t sampleCapacity = 240;

    void addFrame(double frameTimeMilliseconds) noexcept;
    void reset() noexcept;

    [[nodiscard]] std::size_t sampleCount() const noexcept;
    [[nodiscard]] double averageFrameTimeMilliseconds() const noexcept;
    [[nodiscard]] double averageFramesPerSecond() const noexcept;
    [[nodiscard]] double onePercentLowFramesPerSecond() const noexcept;
    [[nodiscard]] double worstFrameTimeMilliseconds() const noexcept;
    // Frame time at percentile p in [0,1] (0.95 = p95: 95% of
    // frames were at most this slow). 0 with no samples.
    [[nodiscard]] double percentileFrameTimeMilliseconds(
        double percentile) const noexcept;
    // Samples slower than the budget (default: 60 FPS frame).
    [[nodiscard]] std::size_t framesOverBudget(
        double budgetMilliseconds = 16.67) const noexcept;

private:
    std::array<double, sampleCapacity> samples_{};
    std::size_t nextIndex_ = 0;
    std::size_t count_ = 0;
};

} // namespace sdie

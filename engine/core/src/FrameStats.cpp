#include "sdie/FrameStats.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace sdie {

void FrameStats::addFrame(double frameTimeMilliseconds) noexcept {
    if (!std::isfinite(frameTimeMilliseconds) || frameTimeMilliseconds <= 0.0) {
        return;
    }

    samples_[nextIndex_] = frameTimeMilliseconds;
    nextIndex_ = (nextIndex_ + 1) % sampleCapacity;
    count_ = std::min(count_ + 1, sampleCapacity);
}

void FrameStats::reset() noexcept {
    samples_.fill(0.0);
    nextIndex_ = 0;
    count_ = 0;
}

std::size_t FrameStats::sampleCount() const noexcept {
    return count_;
}

double FrameStats::averageFrameTimeMilliseconds() const noexcept {
    if (count_ == 0) {
        return 0.0;
    }

    const double total = std::accumulate(samples_.begin(), samples_.begin() + static_cast<std::ptrdiff_t>(count_), 0.0);
    return total / static_cast<double>(count_);
}

double FrameStats::averageFramesPerSecond() const noexcept {
    const double average = averageFrameTimeMilliseconds();
    return average > 0.0 ? 1000.0 / average : 0.0;
}

double FrameStats::onePercentLowFramesPerSecond() const noexcept {
    if (count_ == 0) {
        return 0.0;
    }

    std::array<double, sampleCapacity> sorted{};
    std::copy_n(samples_.begin(), count_, sorted.begin());
    std::sort(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(count_), std::greater<>());

    const std::size_t slowSampleCount = std::max<std::size_t>(1, count_ / 100);
    const double slowTotal = std::accumulate(
        sorted.begin(),
        sorted.begin() + static_cast<std::ptrdiff_t>(slowSampleCount),
        0.0);
    const double slowAverage = slowTotal / static_cast<double>(slowSampleCount);

    return slowAverage > 0.0 ? 1000.0 / slowAverage : 0.0;
}

double FrameStats::worstFrameTimeMilliseconds() const noexcept {
    if (count_ == 0) {
        return 0.0;
    }

    return *std::max_element(samples_.begin(), samples_.begin() + static_cast<std::ptrdiff_t>(count_));
}

double FrameStats::percentileFrameTimeMilliseconds(
    double percentile) const noexcept {
    if (count_ == 0 || !std::isfinite(percentile)) {
        return 0.0;
    }
    std::array<double, sampleCapacity> sorted{};
    std::copy_n(samples_.begin(), count_, sorted.begin());
    std::sort(sorted.begin(),
              sorted.begin() + static_cast<std::ptrdiff_t>(count_));
    const double clamped = std::clamp(percentile, 0.0, 1.0);
    // Nearest-rank: index of the first sample at or above the
    // requested share of the distribution.
    const auto rank = static_cast<std::size_t>(
        std::ceil(clamped * static_cast<double>(count_)));
    const std::size_t index =
        rank == 0 ? 0 : std::min(rank - 1, count_ - 1);
    return sorted[index];
}

std::size_t FrameStats::framesOverBudget(
    double budgetMilliseconds) const noexcept {
    if (!std::isfinite(budgetMilliseconds)) {
        return 0;
    }
    std::size_t over = 0;
    for (std::size_t i = 0; i < count_; ++i) {
        if (samples_[i] > budgetMilliseconds) {
            ++over;
        }
    }
    return over;
}

} // namespace sdie

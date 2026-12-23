#pragma once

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

private:
    std::array<double, sampleCapacity> samples_{};
    std::size_t nextIndex_ = 0;
    std::size_t count_ = 0;
};

} // namespace sdie

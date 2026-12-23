#pragma once

namespace sdie {

class DynamicResolutionController {
public:
    explicit DynamicResolutionController(float targetFrameTimeMilliseconds = 16.67F,
                                         float minimumScale = 0.55F,
                                         float maximumScale = 1.0F) noexcept;

    // Returns true when the render scale changed.
    bool addFrameTime(float frameTimeMilliseconds) noexcept;
    void reset() noexcept;

    [[nodiscard]] float scale() const noexcept;
    [[nodiscard]] float smoothedFrameTimeMilliseconds() const noexcept;

private:
    float targetFrameTimeMilliseconds_;
    float minimumScale_;
    float maximumScale_;
    float scale_ = 1.0F;
    float smoothedFrameTimeMilliseconds_ = 16.67F;
    int framesSinceAdjustment_ = 0;
};

} // namespace sdie

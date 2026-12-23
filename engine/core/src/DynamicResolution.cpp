#include "sdie/DynamicResolution.hpp"

#include <algorithm>

namespace sdie {

DynamicResolutionController::DynamicResolutionController(float targetFrameTimeMilliseconds,
                                                         float minimumScale,
                                                         float maximumScale) noexcept
    : targetFrameTimeMilliseconds_(std::max(targetFrameTimeMilliseconds, 1.0F)),
      minimumScale_(std::clamp(minimumScale, 0.1F, 1.0F)),
      maximumScale_(std::clamp(maximumScale, minimumScale_, 1.0F)),
      scale_(maximumScale_),
      smoothedFrameTimeMilliseconds_(targetFrameTimeMilliseconds_) {}

bool DynamicResolutionController::addFrameTime(float frameTimeMilliseconds) noexcept {
    if (frameTimeMilliseconds <= 0.0F || frameTimeMilliseconds > 250.0F) {
        return false;
    }

    smoothedFrameTimeMilliseconds_ =
        smoothedFrameTimeMilliseconds_ * 0.92F + frameTimeMilliseconds * 0.08F;
    ++framesSinceAdjustment_;
    if (framesSinceAdjustment_ < 30) {
        return false;
    }
    framesSinceAdjustment_ = 0;

    float nextScale = scale_;
    if (smoothedFrameTimeMilliseconds_ > targetFrameTimeMilliseconds_ * 1.08F) {
        nextScale -= 0.05F;
    } else if (smoothedFrameTimeMilliseconds_ < targetFrameTimeMilliseconds_ * 0.82F) {
        nextScale += 0.025F;
    }

    nextScale = std::clamp(nextScale, minimumScale_, maximumScale_);
    const bool changed = nextScale != scale_;
    scale_ = nextScale;
    return changed;
}

void DynamicResolutionController::reset() noexcept {
    scale_ = maximumScale_;
    smoothedFrameTimeMilliseconds_ = targetFrameTimeMilliseconds_;
    framesSinceAdjustment_ = 0;
}

float DynamicResolutionController::scale() const noexcept {
    return scale_;
}

float DynamicResolutionController::smoothedFrameTimeMilliseconds() const noexcept {
    return smoothedFrameTimeMilliseconds_;
}

} // namespace sdie

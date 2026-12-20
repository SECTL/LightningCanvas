#include "core/TwoFingerGesture.h"

#include <cmath>
#include <numbers>

namespace lc::core {
namespace {

constexpr double kMinFingerDistance = 1.0;

double normalizeAngle(double radians) {
    return std::remainder(radians, 2.0 * std::numbers::pi);
}

} // namespace

void TwoFingerGesture::begin(const Vec2& first, const Vec2& second, double timeSeconds) {
    active_ = true;
    previousCentroid_ = (first + second) * 0.5;

    const Vec2 between = second - first;
    previousDistance_ = between.length();
    previousAngle_ = previousDistance_ > kMinFingerDistance ? std::atan2(between.y, between.x) : 0.0;

    centroidVelocity_.reset();
    centroidVelocity_.addSample(previousCentroid_, timeSeconds);
}

TwoFingerGesture::UpdateResult TwoFingerGesture::update(
    const Vec2& first,
    const Vec2& second,
    Viewport& viewport,
    double timeSeconds) {
    UpdateResult result;
    if (!active_) {
        return result;
    }

    const Vec2 centroid = (first + second) * 0.5;
    const Vec2 centroidDelta = centroid - previousCentroid_;
    if (centroidDelta.length() > 1e-9) {
        viewport.transform().panBy(centroidDelta);
        result.panChanged = true;
    }

    const Vec2 between = second - first;
    const double distance = between.length();
    if (distance > kMinFingerDistance) {
        if (previousDistance_ > kMinFingerDistance) {
            const double factor = distance / previousDistance_;
            if (std::abs(factor - 1.0) > 1e-9) {
                result.scaleChanged = viewport.transform().zoomAt(centroid, factor);
            }

            const double angle = std::atan2(between.y, between.x);
            const double angleDelta = normalizeAngle(angle - previousAngle_);
            if (std::abs(angleDelta) > 1e-9) {
                result.rotationChanged = viewport.transform().rotateAt(centroid, angleDelta);
            }
        }

        previousDistance_ = distance;
        previousAngle_ = std::atan2(between.y, between.x);
    }

    previousCentroid_ = centroid;
    centroidVelocity_.addSample(centroid, timeSeconds);
    return result;
}

Vec2 TwoFingerGesture::end(double timeSeconds) {
    active_ = false;
    return centroidVelocity_.velocity(timeSeconds);
}

} // namespace lc::core

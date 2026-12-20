#include "core/TwoFingerGesture.h"

#include <cmath>
#include <numbers>

namespace lc::core {
namespace {

constexpr double kMinFingerDistance = 1.0;
// 双指位移不足这个距离时不判定方向，等凑够一点位移再决定，避免把触控抖动当方向。
constexpr double kAxisDecisionDistance = 8.0;
constexpr double kVerticalSnapHalfAngle = 10.0 * std::numbers::pi / 180.0;

double normalizeAngle(double radians) {
    return std::remainder(radians, 2.0 * std::numbers::pi);
}

bool isNearVertical(const Vec2& displacement) {
    if (displacement.length() < kAxisDecisionDistance) {
        return false;
    }
    // 与竖直线的夹角（向上、向下都算）在 10 度以内。
    const double angleFromVertical =
        std::atan2(std::abs(displacement.x), std::abs(displacement.y));
    return angleFromVertical <= kVerticalSnapHalfAngle + 1e-12;
}

} // namespace

void TwoFingerGesture::begin(
    const Vec2& first,
    const Vec2& second,
    double timeSeconds,
    PanConstraint panConstraint) {
    active_ = true;
    gestureStartCentroid_ = (first + second) * 0.5;
    lastPanCentroid_ = gestureStartCentroid_;
    panAxisState_ = panConstraint == PanConstraint::SnapVerticalWithin10Degrees
        ? PanAxisState::Undecided
        : PanAxisState::Free;

    const Vec2 between = second - first;
    previousDistance_ = between.length();
    previousAngle_ = previousDistance_ > kMinFingerDistance ? std::atan2(between.y, between.x) : 0.0;

    centroidVelocity_.reset();
    centroidVelocity_.addSample(gestureStartCentroid_, timeSeconds);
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

    const auto applyPanSinceLast = [&]() {
        const Vec2 delta = centroid - lastPanCentroid_;
        if (panAxisState_ == PanAxisState::VerticalOnly) {
            if (std::abs(delta.y) > 1e-9) {
                viewport.transform().panBy({0.0, delta.y});
                result.panChanged = true;
            }
        } else if (delta.length() > 1e-9) {
            viewport.transform().panBy(delta);
            result.panChanged = true;
        }
        lastPanCentroid_ = centroid;
    };

    if (panAxisState_ == PanAxisState::Free) {
        applyPanSinceLast();
    } else if (panAxisState_ == PanAxisState::Undecided) {
        const Vec2 fromGestureStart = centroid - gestureStartCentroid_;
        if (fromGestureStart.length() >= kAxisDecisionDistance) {
            panAxisState_ = isNearVertical(fromGestureStart)
                ? PanAxisState::VerticalOnly
                : PanAxisState::Free;
            applyPanSinceLast();
        }
    } else {
        // VerticalOnly：识别后本次手势的余下时间都保持竖直锁定。
        applyPanSinceLast();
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

    centroidVelocity_.addSample(centroid, timeSeconds);
    return result;
}

Vec2 TwoFingerGesture::end(double timeSeconds) {
    active_ = false;
    if (panAxisState_ == PanAxisState::Undecided) {
        // 位移不足以确认方向：既不产生平移，也不产生惯性。
        return {};
    }

    Vec2 velocity = centroidVelocity_.velocity(timeSeconds);
    if (panAxisState_ == PanAxisState::VerticalOnly) {
        // 锁定了竖直方向的手势，惯性也只能继续上下滑。
        velocity.x = 0.0;
    }
    return velocity;
}

} // namespace lc::core

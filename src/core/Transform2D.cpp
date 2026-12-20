#include "core/Transform2D.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lc::core {
namespace {

double normalizeAngle(double radians) {
    return std::remainder(radians, 2.0 * std::numbers::pi);
}

} // namespace

Vec2 Transform2D::map(const Vec2& content) const {
    const double c = std::cos(rotation_);
    const double s = std::sin(rotation_);
    const double scaledX = content.x * scale_;
    const double scaledY = content.y * scale_;
    return {
        scaledX * c - scaledY * s + translation_.x,
        scaledX * s + scaledY * c + translation_.y,
    };
}

Vec2 Transform2D::inverseMap(const Vec2& screen) const {
    const double dx = screen.x - translation_.x;
    const double dy = screen.y - translation_.y;
    const double c = std::cos(rotation_);
    const double s = std::sin(rotation_);
    return {
        (dx * c + dy * s) / scale_,
        (-dx * s + dy * c) / scale_,
    };
}

void Transform2D::panBy(const Vec2& screenDelta) {
    translation_ += screenDelta;
}

bool Transform2D::zoomAt(const Vec2& screenAnchor, double factor) {
    if (!(factor > 0.0) || !std::isfinite(factor)) {
        return false;
    }

    const double targetScale = std::clamp(scale_ * factor, kMinScale, kMaxScale);
    if (std::abs(targetScale - scale_) <= 1e-12) {
        return false;
    }

    // 缩放前后，屏幕锚点下面的内容点保持不动。
    const double ratio = targetScale / scale_;
    translation_ = screenAnchor + (translation_ - screenAnchor) * ratio;
    scale_ = targetScale;
    return true;
}

bool Transform2D::rotateAt(const Vec2& screenAnchor, double deltaRadians) {
    if (!std::isfinite(deltaRadians)) {
        return false;
    }

    const double delta = normalizeAngle(deltaRadians);
    if (std::abs(delta) <= 1e-12) {
        return false;
    }

    const Vec2 offset = translation_ - screenAnchor;
    const double c = std::cos(delta);
    const double s = std::sin(delta);
    translation_ = screenAnchor + Vec2{offset.x * c - offset.y * s, offset.x * s + offset.y * c};
    rotation_ = normalizeAngle(rotation_ + delta);
    return true;
}

void Transform2D::reset() {
    scale_ = 1.0;
    rotation_ = 0.0;
    translation_ = {};
}

} // namespace lc::core

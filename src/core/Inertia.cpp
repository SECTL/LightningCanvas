#include "core/Inertia.h"

#include <algorithm>
#include <cmath>

namespace lc::core {

void Inertia::start(const Vec2& velocity) {
    const double speed = velocity.length();
    if (!(speed >= kMinStartSpeed) || !std::isfinite(speed)) {
        stop();
        return;
    }

    velocity_ = speed > kMaxSpeed ? velocity * (kMaxSpeed / speed) : velocity;
    active_ = true;
}

void Inertia::stop() {
    active_ = false;
    velocity_ = {};
}

Vec2 Inertia::advance(double dtSeconds) {
    if (!active_ || !(dtSeconds > 0.0) || !std::isfinite(dtSeconds)) {
        return {};
    }

    const double dt = std::min(dtSeconds, kMaxStepSeconds);
    const double decay = std::exp(-damping_ * dt);
    // 对指数衰减速度做解析积分，帧率变化时滑行距离保持一致。
    const Vec2 delta = velocity_ * ((1.0 - decay) / damping_);
    velocity_ = velocity_ * decay;

    if (velocity_.length() < kStopSpeed) {
        active_ = false;
        velocity_ = {};
    }
    return delta;
}

void Inertia::setDamping(double damping) {
    if (std::isfinite(damping)) {
        damping_ = std::clamp(damping, 0.1, 100.0);
    }
}

} // namespace lc::core

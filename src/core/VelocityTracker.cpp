#include "core/VelocityTracker.h"

#include <algorithm>

namespace lc::core {

void VelocityTracker::reset() {
    samples_.clear();
}

void VelocityTracker::addSample(const Vec2& position, double timeSeconds) {
    if (!samples_.empty() && timeSeconds < samples_.back().timeSeconds) {
        samples_.clear();
    }

    samples_.push_back({position, timeSeconds});

    // 保留窗口内的样本；至少留两个样本才能算速度。
    while (samples_.size() > 2 && samples_.front().timeSeconds < timeSeconds - kWindowSeconds) {
        samples_.pop_front();
    }
}

Vec2 VelocityTracker::velocity(double nowSeconds) const {
    if (samples_.size() < 2) {
        return {};
    }

    const Sample& newest = samples_.back();
    if (nowSeconds - newest.timeSeconds > kMaxSampleAgeSeconds) {
        return {};
    }

    const double windowStart = newest.timeSeconds - kWindowSeconds;

    auto first = samples_.begin();
    while (first != samples_.end() && first->timeSeconds < windowStart) {
        ++first;
    }
    if (first == samples_.end()) {
        return {};
    }

    const double dt = newest.timeSeconds - first->timeSeconds;
    if (dt < 1e-4) {
        return {};
    }

    return (newest.position - first->position) / dt;
}

} // namespace lc::core

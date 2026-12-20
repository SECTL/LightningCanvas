#pragma once

#include "core/Vec2.h"

#include <deque>

namespace lc::core {

// 用最近一小段时间内的采样估算松手速度（屏幕像素/秒）。
// 如果用户在松手前停顿过久，会主动返回 0，避免“停顿后还甩出去”。
class VelocityTracker {
public:
    static constexpr double kWindowSeconds = 0.10;
    static constexpr double kMaxSampleAgeSeconds = 0.09;

    void reset();
    void addSample(const Vec2& position, double timeSeconds);
    Vec2 velocity(double nowSeconds) const;

private:
    struct Sample {
        Vec2 position;
        double timeSeconds = 0.0;
    };

    std::deque<Sample> samples_;
};

} // namespace lc::core

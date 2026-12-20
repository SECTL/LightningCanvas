#pragma once

#include "core/Vec2.h"

namespace lc::core {

// 屏幕空间中的平移惯性。速度按指数阻尼衰减，速度低于阈值后停止。
class Inertia {
public:
    static constexpr double kDefaultDamping = 4.5; // 1/s
    static constexpr double kMinStartSpeed = 60.0; // px/s
    static constexpr double kStopSpeed = 15.0;     // px/s
    static constexpr double kMaxSpeed = 8000.0;    // px/s
    static constexpr double kMaxStepSeconds = 0.05;

    void start(const Vec2& velocity);
    void stop();

    bool active() const { return active_; }
    Vec2 velocity() const { return velocity_; }

    // 推进 dt 秒，返回这段屏幕位移。非有限或过大的 dt 会被安全截断。
    Vec2 advance(double dtSeconds);

    // 阻尼参数可调：数值越大，滑得越短。
    void setDamping(double damping);
    double damping() const { return damping_; }

private:
    Vec2 velocity_;
    double damping_ = kDefaultDamping;
    bool active_ = false;
};

} // namespace lc::core

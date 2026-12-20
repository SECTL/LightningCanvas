#pragma once

#include "core/VelocityTracker.h"
#include "core/Viewport.h"

namespace lc::core {

// 双指手势：两指中点的移动产生平移，两指距离变化产生缩放，
// 两指连线的角度变化产生旋转。所有输入坐标均为屏幕逻辑坐标。
class TwoFingerGesture {
public:
    struct UpdateResult {
        bool panChanged = false;
        bool scaleChanged = false;
        bool rotationChanged = false;

        bool changed() const { return panChanged || scaleChanged || rotationChanged; }
    };

    void begin(const Vec2& first, const Vec2& second, double timeSeconds);
    UpdateResult update(const Vec2& first, const Vec2& second, Viewport& viewport, double timeSeconds);

    // 结束手势，返回用于启动惯性平移的屏幕速度（px/s）。
    Vec2 end(double timeSeconds);
    bool active() const { return active_; }

private:
    bool active_ = false;
    Vec2 previousCentroid_;
    double previousDistance_ = 0.0;
    double previousAngle_ = 0.0;
    VelocityTracker centroidVelocity_;
};

} // namespace lc::core

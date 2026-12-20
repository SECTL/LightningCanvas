#pragma once

#include "core/VelocityTracker.h"
#include "core/Viewport.h"

namespace lc::core {

// 双指手势：两指中点的移动产生平移，两指距离变化产生缩放，
// 两指连线的角度变化产生旋转。所有输入坐标均为屏幕逻辑坐标。
// 选择 SnapVerticalWithin10Degrees 时，平移需要先移动 8 个逻辑像素来判定方向：
// 若与竖直方向夹角在 ±10° 内，本次手势余下时间以及松手后的惯性都只保留竖直方向。
class TwoFingerGesture {
public:
    // 双指平移的约束方式：
    // - Free：自由二维平移（以后的“调整工具”应使用这一种）；
    // - SnapVerticalWithin10Degrees：笔工具下的双指滑动，方向接近竖直时锁定竖直。
    enum class PanConstraint {
        Free,
        SnapVerticalWithin10Degrees,
    };

    struct UpdateResult {
        bool panChanged = false;
        bool scaleChanged = false;
        bool rotationChanged = false;

        bool changed() const { return panChanged || scaleChanged || rotationChanged; }
    };

    void begin(
        const Vec2& first,
        const Vec2& second,
        double timeSeconds,
        PanConstraint panConstraint = PanConstraint::Free);
    UpdateResult update(const Vec2& first, const Vec2& second, Viewport& viewport, double timeSeconds);

    // 结束手势，返回用于启动惯性平移的屏幕速度（px/s）。
    Vec2 end(double timeSeconds);
    bool active() const { return active_; }

private:
    enum class PanAxisState {
        Free,
        Undecided,
        VerticalOnly,
    };

    bool active_ = false;
    Vec2 gestureStartCentroid_;
    Vec2 lastPanCentroid_;
    double previousDistance_ = 0.0;
    double previousAngle_ = 0.0;
    PanAxisState panAxisState_ = PanAxisState::Free;
    VelocityTracker centroidVelocity_;
};

} // namespace lc::core

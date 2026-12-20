#pragma once

#include "core/Vec2.h"

namespace lc::core {

// 内容坐标 -> 屏幕逻辑坐标的变换：
//   screen = rotation(angle) * (content * scale) + translation
// 旋转方向按屏幕坐标习惯（y 向下），角度为正时内容在屏幕上顺时针旋转。
class Transform2D {
public:
    static constexpr double kMinScale = 0.1;
    static constexpr double kMaxScale = 8.0;

    Vec2 map(const Vec2& content) const;
    Vec2 inverseMap(const Vec2& screen) const;

    void panBy(const Vec2& screenDelta);
    bool zoomAt(const Vec2& screenAnchor, double factor);
    bool rotateAt(const Vec2& screenAnchor, double deltaRadians);

    void reset();

    double scale() const { return scale_; }
    double rotation() const { return rotation_; }
    Vec2 translation() const { return translation_; }

private:
    double scale_ = 1.0;
    double rotation_ = 0.0;
    Vec2 translation_;
};

} // namespace lc::core

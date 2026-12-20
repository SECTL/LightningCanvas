#pragma once

#include "core/Bounds.h"
#include "core/Transform2D.h"

namespace lc::core {

// 画布视口：屏幕尺寸 + 内容到屏幕的变换。
class Viewport {
public:
    void setScreenSize(double width, double height);
    Vec2 screenSize() const { return screenSize_; }

    Transform2D& transform() { return transform_; }
    const Transform2D& transform() const { return transform_; }

    Vec2 screenToContent(const Vec2& screen) const;
    Vec2 contentToScreen(const Vec2& content) const;

    // 当前屏幕矩形在内容坐标中的轴对齐包围盒，用于裁剪与可见 tile 计算。
    Bounds visibleContentBounds() const;

private:
    Vec2 screenSize_;
    Transform2D transform_;
};

} // namespace lc::core

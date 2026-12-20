#pragma once

#include "core/Stroke.h"
#include "core/Transform2D.h"

#include <vector>

namespace lc::core {

struct AreaEraseResult {
    bool changed = false;
    // 只含保留下来的连续点段；id 留给调用方重新分配，bbox 已重算。
    std::vector<Stroke> pieces;
};

// 橡皮算法层。几何判定使用屏幕逻辑坐标和屏幕像素宽度：
// - 面积擦：一个边长 = 宽度的轴对齐矩形跟着指针；指针路径扫过的矩形内，
//   所有笔迹采样点都会被移除，剩余连续点段形成新笔迹（允许断笔）。
// - 线擦：指针路径两侧半径 = 宽度 / 2 的范围内只要碰到笔迹的任意一段，
//   整条笔迹都会被删除。
class Eraser {
public:
    static AreaEraseResult eraseArea(
        const Stroke& stroke,
        const Transform2D& transform,
        const Vec2& eraserFromScreen,
        const Vec2& eraserToScreen,
        double eraserWidthScreen);

    static bool lineHitsStroke(
        const Stroke& stroke,
        const Transform2D& transform,
        const Vec2& eraserFromScreen,
        const Vec2& eraserToScreen,
        double eraserWidthScreen);
};

} // namespace lc::core

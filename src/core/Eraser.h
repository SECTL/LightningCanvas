#pragma once

#include "core/Stroke.h"
#include "core/Transform2D.h"

#include <vector>

namespace lc::core {

// 面积擦黑板擦图片（ICC-CE 资源）的自然尺寸为 38 x 56。
// “粗细”控制宽度，高度按这个比例推导，保证鼠标预览和擦除范围形状一致。
inline constexpr double kAreaEraserHeightOverWidth = 56.0 / 38.0;
// 图片里的黑板擦主体是圆角矩形：rx=4、1px 描边，外轮廓圆角约为 4.5 / 38 的宽度。
inline constexpr double kAreaEraserCornerRadiusOverWidth = 4.5 / 38.0;

struct AreaEraseResult {
    bool changed = false;
    // 只含保留下来的连续点段；id 留给调用方重新分配，bbox 已重算。
    std::vector<Stroke> pieces;
};

// 橡皮算法层。几何判定使用屏幕逻辑坐标和屏幕像素宽度：
// - 面积擦：形状来自 ICC-CE 黑板擦图片的外轮廓——宽 = 粗细、高 = 粗细 * 56/38
//   的圆角矩形跟着指针。指针路径扫过的区域会按笔迹线段做几何裁剪：被盖住的
//   线段真正消失，边界处补出交点；不再只是“删掉落在里面的采样点”。这样即使
//   原笔迹采样点很稀疏，擦出的缺口也不会比黑板擦图标更大。
// - 线擦：只把指针热点（鼠标箭头尖端）当作碰撞点；指针路径只要碰到笔迹
//   可见墨迹（线段中心线两侧各半个笔宽）的任意一段，整条笔迹就会被删除。
//   线擦不使用橡皮的“粗细”滑条。
class Eraser {
public:
    // 当前指针步骤扫过的面积擦轮廓（屏幕逻辑坐标，凸多边形）。
    // 控制器每个 pointer 事件只计算一次，再交给所有笔迹复用。
    static std::vector<Vec2> areaSweepPolygon(
        const Vec2& eraserFromScreen,
        const Vec2& eraserToScreen,
        double eraserWidthScreen);

    // 使用已经算好的扫过区域执行面积擦。sweepPolygonScreen 由 areaSweepPolygon 生成。
    static AreaEraseResult eraseArea(
        const Stroke& stroke,
        const Transform2D& transform,
        const std::vector<Vec2>& sweepPolygonScreen);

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
        const Vec2& eraserToScreen);
};

} // namespace lc::core

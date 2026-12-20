#pragma once

#include "core/ActiveStroke.h"
#include "core/Stroke.h"
#include "core/TileCache.h"
#include "core/Viewport.h"

#include <vector>

namespace lc::render {

// 纯 C++ 渲染接口。调用方（Qt 或未来的 Slint 适配层）负责决定：
// - 遍历哪些可见 tile；
// - 哪些 tile 脏了需要重建；
// - 何时使用 tile 位图、何时矢量回退。
// 具体实现负责真正画像素和持有 tile 位图。
class ICanvasRenderer {
public:
    virtual ~ICanvasRenderer() = default;

    // 开始一帧。pixelsPerContentUnit 是 tile 位图的物理像素密度
    // （通常 = 当前缩放 * 屏幕 devicePixelRatio）。
    virtual void beginFrame(const core::Viewport& viewport, double pixelsPerContentUnit) = 0;

    // 用背景色清空整个目标区域。
    virtual void clear() = 0;

    // 桌面透明覆盖层需要把目标区域清成透明，而不是不透明的白色。
    virtual void setTransparentBackground(bool transparent) = 0;

    // 重建一个 tile 的位图并立即画到当前帧。strokes 为与该 tile 相交的笔迹。
    virtual void rebuildTile(
        const core::TileKey& tile,
        const std::vector<const core::Stroke*>& strokes) = 0;

    // 直接画一个已经缓存的 tile 位图。
    virtual void drawTile(const core::TileKey& tile) = 0;

    // 矢量绘制一条已完成笔迹（缩放中的临时回退路径）。
    virtual void drawStroke(const core::Stroke& stroke) = 0;

    // 矢量绘制活跃笔迹（永远不缓存）。
    virtual void drawActiveStroke(const core::ActiveStroke& stroke) = 0;

    virtual void endFrame() = 0;
};

} // namespace lc::render

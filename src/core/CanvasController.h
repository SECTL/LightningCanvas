#pragma once

#include "core/ActiveStroke.h"
#include "core/Brush.h"
#include "core/Document.h"
#include "core/Inertia.h"
#include "core/PointerEvent.h"
#include "core/TileCache.h"
#include "core/TwoFingerGesture.h"
#include "core/Viewport.h"

#include <array>
#include <cstdint>
#include <map>
#include <unordered_map>
#include <unordered_set>

namespace lc::core {

// 白板交互状态机（纯 C++）：
// - 单指 / 鼠标 / 笔：画当前笔迹（activeStrokes: pointerId -> ActiveStroke）；
// - 双指：平移 + 缩放 + 旋转，松手后平移惯性；
// - 任何按下都会立即停止正在进行的惯性；
// - 缩放过程中改用矢量重绘，手势结束后统一把 tile 标脏并按新分辨率重建。
class CanvasController {
public:
    void setViewportSize(double width, double height);

    const Viewport& viewport() const { return viewport_; }
    const Document& document() const { return document_; }
    const TileCache& tileCache() const { return tileCache_; }
    const std::unordered_map<PointerId, ActiveStroke>& activeStrokes() const { return activeStrokes_; }

    const Brush& brush() const { return brush_; }
    void setBrush(const Brush& brush) { brush_ = brush; }

    void handlePointerDown(const PointerEvent& event);
    void handlePointerMove(const PointerEvent& event);
    void handlePointerUp(const PointerEvent& event);
    void handlePointerCancel(const PointerEvent& event);
    void cancelAllPointers();

    // 给鼠标 / 滚轮等调试输入使用；触摸双指由 handlePointer* 内部处理。
    void panBy(const Vec2& screenDelta);
    bool zoomAt(const Vec2& screenAnchor, double factor);
    bool rotateAt(const Vec2& screenAnchor, double deltaRadians);
    void resetView();

    void startInertia(const Vec2& screenVelocity);
    void stopInertia();
    void advanceInertia(double dtSeconds);
    bool inertiaActive() const { return inertia_.active(); }
    void setInertiaDamping(double damping) { inertia_.setDamping(damping); }

    // false 表示当前处于缩放中的矢量回退绘制。
    bool useTileCache() const { return !vectorFallback_; }
    bool isTouchGestureActive() const { return gestureActive_; }

    void markTileClean(const TileKey& tile) { tileCache_.markClean(tile); }

private:
    void beginStroke(const PointerEvent& event);
    void appendPoint(const PointerEvent& event);
    void finishStroke(PointerId pointerId);
    void cancelActiveStrokes();

    void handleTouchDown(const PointerEvent& event);
    void handleTouchMove(const PointerEvent& event);
    void handleTouchUp(const PointerEvent& event);
    void beginTwoFingerGesture(double timeSeconds);
    void updateTwoFingerGesture(double timeSeconds);
    void endTwoFingerGesture(double timeSeconds);

    Point makePoint(const PointerEvent& event, double strokeStartSeconds) const;

    Viewport viewport_;
    Document document_;
    TileCache tileCache_;
    Brush brush_;
    Inertia inertia_;
    TwoFingerGesture twoFinger_;

    // 多指书写的基础：每个 pointerId 有独立的活跃笔迹。
    std::unordered_map<PointerId, ActiveStroke> activeStrokes_;
    std::unordered_map<PointerId, double> strokeStartSeconds_;

    std::map<PointerId, Vec2> touchPositions_;
    std::array<PointerId, 2> gesturePointers_{0, 0};
    bool gestureActive_ = false;
    bool blockSingleTouchDrawing_ = false;

    // 某根手指按下时恰好在停止惯性，因此这一下只负责“按住”，不产生笔迹。
    std::unordered_set<PointerId> inertiaSuppressedPointers_;

    // 双指先后抬起时，先记住速度，等最后一根手指离开再决定是否开始惯性。
    bool pendingInertiaValid_ = false;
    Vec2 pendingInertiaVelocity_;
    double pendingInertiaTime_ = 0.0;
    static constexpr double kFlingReleaseWindowSeconds = 0.15;

    bool vectorFallback_ = false;
    bool tileScaleDirty_ = false;
};

} // namespace lc::core

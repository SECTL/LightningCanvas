#pragma once

#include "core/ActiveStroke.h"
#include "core/Brush.h"
#include "core/Document.h"
#include "core/Inertia.h"
#include "core/PointerEvent.h"
#include "core/TileCache.h"
#include "core/Tool.h"
#include "core/TwoFingerGesture.h"
#include "core/UndoStack.h"
#include "core/VelocityTracker.h"
#include "core/Viewport.h"

#include <array>
#include <cstdint>
#include <map>
#include <unordered_map>
#include <unordered_set>

namespace lc::core {

// 白板交互状态机（纯 C++）：
// - 单指 / 鼠标 / 笔：按当前工具（笔 / 面积擦 / 线擦 / 调整）操作；
// - 第二根手指按下：单页多指移动模式下先提交当前笔迹 / 结束橡皮拖拽，再进入
//   双指手势；多页多指书写模式下笔 / 橡皮的每个触点独立操作，不进入双指手势；
// - 双指：平移 + 缩放 + 旋转；笔工具下的近竖直双指平移锁定竖直；
// - 松手后平移惯性；近竖直锁定的手势，惯性也只沿竖直方向；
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

    Tool tool() const { return tool_; }
    void setTool(Tool tool) { tool_ = tool; }

    // 多页模式滑块的“多指书写”状态：笔 / 橡皮下每个触点独立落笔，不进入双指手势。
    void setMultiFingerWriteMode(bool enabled) { multiFingerWrite_ = enabled; }
    bool multiFingerWriteMode() const { return multiFingerWrite_; }

    // 橡皮宽度使用屏幕逻辑像素；命中判定时会按当前缩放转换到内容坐标。
    double eraserWidthScreen() const { return eraserWidthScreen_; }
    void setEraserWidthScreen(double width);

    bool canUndo() const { return undoStack_.canUndo(); }
    bool canRedo() const { return undoStack_.canRedo(); }
    bool undo();
    bool redo();
    bool clearDocument();
    bool hasCommittedStrokes() const { return !document_.strokes().empty(); }

    void handlePointerDown(const PointerEvent& event);
    void handlePointerMove(const PointerEvent& event);
    void handlePointerUp(const PointerEvent& event);
    void handlePointerCancel(const PointerEvent& event);
    void cancelAllPointers();

    // Qt 的一次 QTouchEvent 可能同时带有多根手指的位置变化。
    // 调用方可以先 beginTouchFrame()，依次投递本帧的所有指针事件，
    // 再 endTouchFrame()：双指手势只按本帧最终位置更新一次，避免把同一帧
    // 拆成多次中间缩放 / 旋转。
    void beginTouchFrame();
    void endTouchFrame();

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
    struct EraseSession {
        Tool tool = Tool::EraserArea;
        Vec2 lastScreenPosition;
        double widthScreen = 24.0;
    };

    void startPointerTool(const PointerEvent& event);
    void continuePointerTool(const PointerEvent& event);
    void beginStroke(const PointerEvent& event);
    void appendPoint(const PointerEvent& event);
    void finishStroke(PointerId pointerId);
    void finishActiveStrokes();
    void beginErase(const PointerEvent& event);
    void updateErase(const PointerEvent& event);
    void finishEraseAt(PointerId pointerId, const Vec2& screenPosition);
    void finishActiveErases();
    void applyEraseStep(EraseSession& session, const Vec2& toScreen);

    void beginAdjust(const PointerEvent& event);
    void updateAdjust(const PointerEvent& event);
    void finishAdjust(PointerId pointerId, double timeSeconds, bool allowInertia);
    void finishActiveAdjust();

    void handleTouchDown(const PointerEvent& event);
    void handleTouchMove(const PointerEvent& event);
    void handleTouchUp(const PointerEvent& event);
    void flushDeferredTouchGesture();
    void beginTwoFingerGesture(double timeSeconds);
    void updateTwoFingerGesture(double timeSeconds);
    void endTwoFingerGesture(double timeSeconds);

    Point makePoint(const PointerEvent& event, double strokeStartSeconds) const;

    Viewport viewport_;
    Document document_;
    TileCache tileCache_;
    UndoStack undoStack_;
    Brush brush_;
    Tool tool_ = Tool::Pen;
    double eraserWidthScreen_ = 24.0;
    Inertia inertia_;
    TwoFingerGesture twoFinger_;

    // 多指书写的基础：每个 pointerId 有独立的活跃笔迹。
    std::unordered_map<PointerId, ActiveStroke> activeStrokes_;
    std::unordered_map<PointerId, double> strokeStartSeconds_;
    std::unordered_map<PointerId, EraseSession> eraseSessions_;

    bool multiFingerWrite_ = false;
    bool adjustActive_ = false;
    PointerId adjustPointer_ = 0;
    Vec2 lastAdjustScreen_;
    VelocityTracker adjustVelocity_;

    std::map<PointerId, Vec2> touchPositions_;
    std::array<PointerId, 2> gesturePointers_{0, 0};
    bool gestureActive_ = false;
    bool blockSingleTouchDrawing_ = false;
    int touchFrameDepth_ = 0;
    bool touchGestureUpdatePending_ = false;
    double touchFrameTime_ = 0.0;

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

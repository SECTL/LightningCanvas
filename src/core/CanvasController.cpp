#include "core/CanvasController.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace lc::core {
namespace {

float sanitizePressure(float pressure) {
    if (!std::isfinite(pressure)) {
        return 1.0f;
    }
    return std::clamp(pressure, 0.0f, 1.0f);
}

std::uint32_t relativeTimeMs(double nowSeconds, double startSeconds) {
    const double elapsedMs = (nowSeconds - startSeconds) * 1000.0;
    if (!(elapsedMs > 0.0)) {
        return 0;
    }
    constexpr double kMaxMs = static_cast<double>(std::numeric_limits<std::uint32_t>::max());
    if (elapsedMs >= kMaxMs) {
        return std::numeric_limits<std::uint32_t>::max();
    }
    return static_cast<std::uint32_t>(std::llround(elapsedMs));
}

} // namespace

void CanvasController::setViewportSize(double width, double height) {
    viewport_.setScreenSize(width, height);
}

void CanvasController::handlePointerDown(const PointerEvent& event) {
    // 不管是手指还是鼠标：按下即停止惯性。这一下只负责“按住”，
    // 不立刻落笔，避免用户想按停画布时留下一个多余的点。
    if (inertia_.active()) {
        inertia_.stop();
        inertiaSuppressedPointers_.insert(event.id);
    }

    if (event.kind == PointerKind::Touch) {
        handleTouchDown(event);
        return;
    }

    if (inertiaSuppressedPointers_.find(event.id) == inertiaSuppressedPointers_.end()) {
        beginStroke(event);
    }
}

void CanvasController::handlePointerMove(const PointerEvent& event) {
    if (event.kind == PointerKind::Touch) {
        handleTouchMove(event);
        return;
    }
    appendPoint(event);
}

void CanvasController::handlePointerUp(const PointerEvent& event) {
    if (event.kind == PointerKind::Touch) {
        handleTouchUp(event);
        return;
    }

    finishStroke(event.id);
    inertiaSuppressedPointers_.erase(event.id);
}

void CanvasController::handlePointerCancel(const PointerEvent&) {
    // 平台取消一次指针序列时，整次交互都不应留下未完成的笔迹或手势。
    cancelAllPointers();
}

void CanvasController::beginTouchFrame() {
    if (touchFrameDepth_ == 0) {
        touchGestureUpdatePending_ = false;
        touchFrameTime_ = 0.0;
    }
    ++touchFrameDepth_;
}

void CanvasController::endTouchFrame() {
    if (touchFrameDepth_ <= 0) {
        return;
    }
    --touchFrameDepth_;
    if (touchFrameDepth_ > 0) {
        return;
    }
    flushDeferredTouchGesture();
}

void CanvasController::flushDeferredTouchGesture() {
    if (!touchGestureUpdatePending_) {
        return;
    }
    touchGestureUpdatePending_ = false;
    if (gestureActive_) {
        updateTwoFingerGesture(touchFrameTime_);
    }
}

void CanvasController::cancelAllPointers() {
    gestureActive_ = false;
    pendingInertiaValid_ = false;
    touchPositions_.clear();
    activeStrokes_.clear();
    strokeStartSeconds_.clear();
    inertiaSuppressedPointers_.clear();
    blockSingleTouchDrawing_ = false;
    touchGestureUpdatePending_ = false;
    inertia_.stop();

    if (tileScaleDirty_) {
        tileCache_.invalidateAll();
        tileScaleDirty_ = false;
    }
    vectorFallback_ = false;
}

void CanvasController::beginStroke(const PointerEvent& event) {
    if (activeStrokes_.find(event.id) != activeStrokes_.end()) {
        return;
    }

    const std::int64_t startTimeMs = static_cast<std::int64_t>(std::llround(event.timeSeconds * 1000.0));
    ActiveStroke active(document_.allocateStrokeId(), kDefaultLayerId, brush_, startTimeMs);
    active.append(makePoint(event, event.timeSeconds));

    strokeStartSeconds_[event.id] = event.timeSeconds;
    activeStrokes_.emplace(event.id, std::move(active));
}

void CanvasController::appendPoint(const PointerEvent& event) {
    const auto active = activeStrokes_.find(event.id);
    if (active == activeStrokes_.end()) {
        return;
    }

    const auto start = strokeStartSeconds_.find(event.id);
    const double startSeconds = start != strokeStartSeconds_.end() ? start->second : event.timeSeconds;
    active->second.append(makePoint(event, startSeconds));
}

void CanvasController::finishStroke(PointerId pointerId) {
    const auto active = activeStrokes_.find(pointerId);
    if (active == activeStrokes_.end()) {
        strokeStartSeconds_.erase(pointerId);
        return;
    }

    Stroke stroke = active->second.finish();
    activeStrokes_.erase(active);
    strokeStartSeconds_.erase(pointerId);

    tileCache_.markDirtyForStroke(stroke);
    document_.addStroke(std::move(stroke));
}

void CanvasController::finishActiveStrokes() {
    // 先把正在写的每一指笔迹都正常提交，再进入双指手势。
    // 第二根手指可能只是袖子/手掌蹭到，不能因此丢掉已经写下的内容。
    std::vector<PointerId> activeIds;
    activeIds.reserve(activeStrokes_.size());
    for (const auto& entry : activeStrokes_) {
        activeIds.push_back(entry.first);
    }
    for (PointerId pointerId : activeIds) {
        finishStroke(pointerId);
    }
}

Point CanvasController::makePoint(const PointerEvent& event, double strokeStartSeconds) const {
    const Vec2 content = viewport_.screenToContent(event.position);
    Point point;
    point.x = content.x;
    point.y = content.y;
    point.pressure = sanitizePressure(event.pressure);
    point.timeMs = relativeTimeMs(event.timeSeconds, strokeStartSeconds);
    return point;
}

void CanvasController::handleTouchDown(const PointerEvent& event) {
    if (gestureActive_) {
        touchPositions_[event.id] = event.position;
        return;
    }

    if (touchPositions_.find(event.id) != touchPositions_.end()) {
        touchPositions_[event.id] = event.position;
        return;
    }

    touchPositions_.emplace(event.id, event.position);

    if (touchPositions_.size() >= 2) {
        beginTwoFingerGesture(event.timeSeconds);
        return;
    }

    if (!blockSingleTouchDrawing_
        && inertiaSuppressedPointers_.find(event.id) == inertiaSuppressedPointers_.end()) {
        beginStroke(event);
    }
}

void CanvasController::handleTouchMove(const PointerEvent& event) {
    const auto touch = touchPositions_.find(event.id);
    if (touch == touchPositions_.end()) {
        return;
    }

    touch->second = event.position;
    if (gestureActive_) {
        if (event.id == gesturePointers_[0] || event.id == gesturePointers_[1]) {
            if (touchFrameDepth_ > 0) {
                touchGestureUpdatePending_ = true;
                touchFrameTime_ = std::max(touchFrameTime_, event.timeSeconds);
            } else {
                updateTwoFingerGesture(event.timeSeconds);
            }
        }
        return;
    }

    appendPoint(event);
}

void CanvasController::handleTouchUp(const PointerEvent& event) {
    // 若同一帧里还有未应用的手指移动，先更新一次双指手势，再处理抬起。
    flushDeferredTouchGesture();
    touchPositions_.erase(event.id);
    inertiaSuppressedPointers_.erase(event.id);

    if (gestureActive_) {
        const bool wasGesturePointer =
            event.id == gesturePointers_[0] || event.id == gesturePointers_[1];
        if (wasGesturePointer || touchPositions_.size() < 2) {
            endTwoFingerGesture(event.timeSeconds);
        }
    }

    finishStroke(event.id);

    if (touchPositions_.empty()) {
        blockSingleTouchDrawing_ = false;

        // 双指先后抬起：最后一根手指离开时，如果还在很短的窗口内，就接着滑。
        if (pendingInertiaValid_ && !gestureActive_) {
            const bool fresh =
                event.timeSeconds - pendingInertiaTime_ <= kFlingReleaseWindowSeconds;
            const Vec2 velocity = fresh ? pendingInertiaVelocity_ : Vec2{};
            pendingInertiaValid_ = false;
            if (fresh) {
                inertia_.start(velocity);
            }
        }
    }
}

void CanvasController::beginTwoFingerGesture(double timeSeconds) {
    if (touchPositions_.size() < 2) {
        return;
    }

    auto first = touchPositions_.begin();
    const PointerId firstId = first->first;
    const Vec2 firstPosition = first->second;
    ++first;
    const PointerId secondId = first->first;
    const Vec2 secondPosition = first->second;

    // 第二根手指落下时先把正在写的笔迹压平提交，绝不取消；
    // 然后才进入双指手势。
    finishActiveStrokes();

    gesturePointers_ = {firstId, secondId};
    touchGestureUpdatePending_ = false;
    // 阶段 1 只有笔工具：双指滑动使用竖直锁定策略。
    // 以后的“调整工具”应传 PanConstraint::Free，不启用这个锁定。
    twoFinger_.begin(
        firstPosition,
        secondPosition,
        timeSeconds,
        TwoFingerGesture::PanConstraint::SnapVerticalWithin10Degrees);
    gestureActive_ = true;
    blockSingleTouchDrawing_ = true;
    pendingInertiaValid_ = false;
    inertiaSuppressedPointers_.erase(firstId);
    inertiaSuppressedPointers_.erase(secondId);
}

void CanvasController::updateTwoFingerGesture(double timeSeconds) {
    const auto first = touchPositions_.find(gesturePointers_[0]);
    const auto second = touchPositions_.find(gesturePointers_[1]);
    if (first == touchPositions_.end() || second == touchPositions_.end()) {
        return;
    }

    const TwoFingerGesture::UpdateResult result =
        twoFinger_.update(first->second, second->second, viewport_, timeSeconds);

    if (result.scaleChanged) {
        // 缩放中的 tile 位图分辨率已经不对：先矢量重绘，手势结束后再重建。
        vectorFallback_ = true;
        tileScaleDirty_ = true;
    }
}

void CanvasController::endTwoFingerGesture(double timeSeconds) {
    if (!gestureActive_) {
        return;
    }

    flushDeferredTouchGesture();
    const Vec2 releaseVelocity = twoFinger_.end(timeSeconds);
    gestureActive_ = false;

    if (tileScaleDirty_) {
        tileCache_.invalidateAll();
        tileScaleDirty_ = false;
    }
    vectorFallback_ = false;

    if (touchPositions_.empty()) {
        pendingInertiaValid_ = false;
        inertia_.start(releaseVelocity);
        return;
    }

    // 还有手指按在屏幕上时不滑动画布；等最后一根手指离开时再判断。
    if (releaseVelocity.length() >= Inertia::kMinStartSpeed) {
        pendingInertiaValid_ = true;
        pendingInertiaVelocity_ = releaseVelocity;
        pendingInertiaTime_ = timeSeconds;
    } else {
        pendingInertiaValid_ = false;
    }
}

void CanvasController::panBy(const Vec2& screenDelta) {
    viewport_.transform().panBy(screenDelta);
}

bool CanvasController::zoomAt(const Vec2& screenAnchor, double factor) {
    if (gestureActive_) {
        return false;
    }

    if (!viewport_.transform().zoomAt(screenAnchor, factor)) {
        return false;
    }

    tileCache_.invalidateAll();
    tileScaleDirty_ = false;
    vectorFallback_ = false;
    return true;
}

bool CanvasController::rotateAt(const Vec2& screenAnchor, double deltaRadians) {
    if (gestureActive_) {
        return false;
    }
    return viewport_.transform().rotateAt(screenAnchor, deltaRadians);
}

void CanvasController::resetView() {
    cancelAllPointers();
    viewport_.transform().reset();
    tileCache_.invalidateAll();
}

void CanvasController::startInertia(const Vec2& screenVelocity) {
    if (gestureActive_) {
        return;
    }
    inertia_.start(screenVelocity);
}

void CanvasController::stopInertia() {
    inertia_.stop();
}

void CanvasController::advanceInertia(double dtSeconds) {
    if (!inertia_.active()) {
        return;
    }

    const Vec2 delta = inertia_.advance(dtSeconds);
    if (delta.x != 0.0 || delta.y != 0.0) {
        viewport_.transform().panBy(delta);
    }
}

} // namespace lc::core

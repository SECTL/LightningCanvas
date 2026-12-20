#pragma once

#include "core/Vec2.h"

#include <cstdint>

namespace lc::core {

using PointerId = std::uint64_t;

enum class PointerKind {
    Mouse,
    Touch,
    Pen,
};

enum class PointerPhase {
    Down,
    Move,
    Up,
    Cancel,
};

// 纯 C++ 的输入事件契约。Qt Widgets / 未来的其它 UI 层负责把平台事件
// 翻译成这个结构，再交给 CanvasController。
struct PointerEvent {
    PointerId id = 0;
    PointerPhase phase = PointerPhase::Move;
    Vec2 position; // 屏幕逻辑坐标（相对画布左上角）
    float pressure = 1.0f;
    double timeSeconds = 0.0;
    PointerKind kind = PointerKind::Mouse;
};

} // namespace lc::core

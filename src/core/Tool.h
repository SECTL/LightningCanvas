#pragma once

namespace lc::core {

// 当前单指针 / 单指使用的工具。双指手势始终由控制器单独处理。
enum class Tool {
    Pen,
    EraserArea,
    EraserLine,
    Adjust,
};

inline constexpr bool isEraserTool(Tool tool) {
    return tool == Tool::EraserArea || tool == Tool::EraserLine;
}

inline constexpr bool isAdjustTool(Tool tool) {
    return tool == Tool::Adjust;
}

} // namespace lc::core

#pragma once

namespace lc::qt {

// 阶段 3 的界面状态：
// - Whiteboard：白板模式；
// - DesktopPointer：桌面模式的鼠标/穿透预览状态（简化工具栏）；
// - DesktopAnnotating：桌面模式的批注状态（完整工具栏）。
// 真正的透明覆盖层和鼠标穿透在阶段 4 接入。
enum class WorkspaceMode {
    Whiteboard,
    DesktopPointer,
    DesktopAnnotating,
};

} // namespace lc::qt

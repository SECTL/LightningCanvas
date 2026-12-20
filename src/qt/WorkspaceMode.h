#pragma once

namespace lc::qt {

// 当前界面状态：
// - Whiteboard：白底白板模式（完整工具栏、白板专属选项）；
// - DesktopPointer：桌面鼠标状态（简化工具栏，透明覆盖层鼠标穿透）；
// - DesktopAnnotating：桌面批注状态（完整工具栏，透明覆盖层接收输入）。
enum class WorkspaceMode {
    Whiteboard,
    DesktopPointer,
    DesktopAnnotating,
};

} // namespace lc::qt

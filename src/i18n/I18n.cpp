#include "i18n/I18n.h"

namespace lc::i18n {
namespace {

struct Entry {
    Key key;
    std::string_view zhCn;
    std::string_view enUs;
};

// 新增文本时同时补上中英文；漏掉的 key 会返回空字符串。
constexpr Entry kEntries[] = {
    {Key::MainWindowTitle, "LightningCanvas 批注白板", "LightningCanvas Whiteboard"},
    {Key::CanvasHint,
     "左键书写 · 右键/中键拖动平移（松手后惯性滑动）\n"
     "滚轮缩放 · Shift+滚轮旋转 · R 复位视角\n"
     "触屏：单指书写，双指平移 / 缩放 / 旋转\n"
     "双指近竖直滑动（±10°）会锁定为上下滑动",
     "Left drag: draw · Right/middle drag: pan (flings on release)\n"
     "Wheel: zoom · Shift+wheel: rotate · R: reset view\n"
     "Touch: one finger draws, two fingers pan / pinch-zoom / rotate\n"
     "Near-vertical two-finger pans (±10°) lock to up/down"},
    {Key::ToolPen, "笔", "Pen"},
    {Key::ToolEraser, "橡皮", "Eraser"},
    {Key::EraserWidth, "粗细", "Thickness"},
    {Key::EraserMode, "模式", "Mode"},
    {Key::EraserArea, "面积擦", "Area"},
    {Key::EraserLine, "线擦", "Stroke"},
    {Key::Clear, "清空", "Clear"},
    {Key::Undo, "撤销", "Undo"},
    {Key::Redo, "重做", "Redo"},
    {Key::ToolMouse, "鼠标", "Mouse"},
    {Key::ToolLasso, "套索选", "Lasso"},
    {Key::ToolAdjust, "调整", "Adjust"},
    {Key::ToolMathDraw, "数学绘图", "Math drawing"},
    {Key::ToolOpenFile, "打开文件", "Open file"},
    {Key::ToolTools, "工具", "Tools"},
    {Key::ToolExitWhiteboard, "退出白板", "Exit whiteboard"},
    {Key::ToolHide, "隐藏", "Hide"},
    {Key::PenOpacity, "透明", "Opacity"},
    {Key::PenOpacityTooltip, "不透明度：100 表示完全不透明", "Opacity: 100 is fully opaque"},
    {Key::Palette, "调色盘", "Palette"},
    {Key::PagePrevious, "上一页", "Previous page"},
    {Key::PageNextNew, "下一页 / 新页面", "Next / new page"},
    {Key::PageSelect, "选择页面", "Select page"},
    {Key::PageIndicator, "%1/%2 页面", "%1/%2 page"},
    {Key::PageNumber, "第 %1 页", "Page %1"},
    {Key::ModeSinglePage, "无限单页，多指移动", "Single page, multi-finger pan"},
    {Key::ModeMultiPage, "多页切换，多指书写", "Multi-page, multi-finger write"},
    {Key::Settings, "设置", "Settings"},
    {Key::SettingsPlaceholder,
     "设置面板（占位）\n\n详细设置将在后续阶段加入。",
     "Settings panel (placeholder)\n\nDetailed settings will be added in a later stage."},
    {Key::ToggleMainWindow, "显示/隐藏主窗口", "Show/hide main window"},
    {Key::WhiteboardMode, "白板模式", "Whiteboard mode"},
    {Key::Quit, "退出", "Quit"},
    {Key::Close, "关闭", "Close"},
    {Key::PlaceholderTooltip, "占位按钮（后续阶段实现）", "Placeholder (later stage)"},
    {Key::DragToolbarTooltip, "按住拖动工具栏", "Drag the toolbar"},
    {Key::ExitWhiteboardTooltip,
     "进入桌面模式（阶段 4 接入透明覆盖层和鼠标穿透）",
     "Enter desktop mode (transparent overlay and pointer pass-through arrive in stage 4)"},
    {Key::DesktopPointerTooltip,
     "回到鼠标模式（阶段 4 接入真实穿透）",
     "Return to mouse mode (real click-through arrives in stage 4)"},
};

} // namespace

std::string_view text(Key key, Language language) {
    for (const Entry& entry : kEntries) {
        if (entry.key != key) {
            continue;
        }
        return language == Language::English ? entry.enUs : entry.zhCn;
    }
    return {};
}

} // namespace lc::i18n

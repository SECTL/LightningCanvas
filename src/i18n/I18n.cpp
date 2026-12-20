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
     "触屏：单指按当前工具操作；双指行为跟随上方模式滑块\n"
     "调整工具：单指平移，双指缩放 / 旋转",
     "Left drag: draw · Right/middle drag: pan (flings on release)\n"
     "Wheel: zoom · Shift+wheel: rotate · R: reset view\n"
     "Touch: one finger uses the current tool; two-finger behavior follows the mode slider\n"
     "Adjust: one finger pans, two fingers pinch-zoom / rotate"},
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
     "其他设置将在后续版本加入。",
     "More settings will be added later."},
    {Key::ToggleMainWindow, "显示/隐藏主窗口", "Show/hide main window"},
    {Key::WhiteboardMode, "白板模式", "Whiteboard mode"},
    {Key::Quit, "退出", "Quit"},
    {Key::Close, "关闭", "Close"},
    {Key::PlaceholderTooltip, "占位按钮（后续阶段实现）", "Placeholder (later stage)"},
    {Key::DragToolbarTooltip, "按住拖动工具栏", "Drag the toolbar"},
    {Key::ExitWhiteboardTooltip,
     "切换到桌面模式",
     "Switch to desktop mode"},
    {Key::DesktopPointerTooltip,
     "回到鼠标模式（鼠标穿透）",
     "Return to mouse mode (click-through)"},
    {Key::AdjustHint,
     "单指平移 · 双指缩放旋转",
     "One-finger pan · two-finger pinch/rotate"},
    {Key::Language, "语言", "Language"},
    {Key::LanguageChinese, "简体中文", "Simplified Chinese"},
    {Key::LanguageEnglish, "English", "English"},
    {Key::ToolScreenshot, "截图", "Screenshot"},
    {Key::ToolSave, "保存", "Save"},
    {Key::ToolImport, "导入", "Import"},
    {Key::ToolVideoPresenter, "视频展台", "Document camera"},
    {Key::ToolFileExplorer, "文件资源管理器", "File Explorer"},
    {Key::ToolUsbDrive, "U盘", "USB drive"},
    {Key::ToolQQ, "QQ", "QQ"},
    {Key::ToolWeChat, "微信", "WeChat"},
    {Key::ToolDingTalk, "钉钉", "DingTalk"},
    {Key::ToolFeishu, "飞书", "Feishu"},
    {Key::ToolBrowser, "浏览器", "Browser"},
    {Key::ToolRollCall, "点名", "Roll call"},
    {Key::ToolFaceExtract, "人脸抽取", "Face extraction"},
    {Key::ToolOpenSettings, "打开设置", "Open settings"},
    {Key::ToolOpenWhiteboard, "打开白板", "Open whiteboard"},
    {Key::ToolsPanelTooltip, "打开 / 关闭工具面板", "Toggle tools panel"},
    {Key::FileExplorerThisPcTooltip, "打开此电脑", "Open This PC"},
    {Key::FileExplorerUsbTooltip,
     "打开第一个移动存储设备（%1）",
     "Open the first removable drive (%1)"},
};

Language gCurrentLanguage = Language::ChineseSimplified;

} // namespace

Language currentLanguage() {
    return gCurrentLanguage;
}

void setLanguage(Language language) {
    gCurrentLanguage = language;
}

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

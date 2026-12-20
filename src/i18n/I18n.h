#pragma once

#include <string_view>

namespace lc::i18n {

enum class Language {
    ChineseSimplified,
    English,
};

// UI 文本一律通过 key 获取，不在窗口代码里散落字符串。
enum class Key {
    MainWindowTitle,
    CanvasHint,
    ToolPen,
    ToolEraser,
    EraserWidth,
    EraserMode,
    EraserArea,
    EraserLine,
    Clear,
    Undo,
    Redo,
    ToolMouse,
    ToolLasso,
    ToolAdjust,
    ToolMathDraw,
    ToolOpenFile,
    ToolTools,
    ToolExitWhiteboard,
    ToolHide,
    PenOpacity,
    PenOpacityTooltip,
    Palette,
    PagePrevious,
    PageNextNew,
    PageSelect,
    PageIndicator,
    PageNumber,
    ModeSinglePage,
    ModeMultiPage,
    Settings,
    SettingsPlaceholder,
    ToggleMainWindow,
    WhiteboardMode,
    Quit,
    Close,
    PlaceholderTooltip,
    DragToolbarTooltip,
    ExitWhiteboardTooltip,
    DesktopPointerTooltip,
};

// 阶段 0 默认中文；阶段 4 接入语言切换时，由 UI 传入当前 Language。
std::string_view text(Key key, Language language = Language::ChineseSimplified);

} // namespace lc::i18n

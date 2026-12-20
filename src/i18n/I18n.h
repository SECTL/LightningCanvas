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
    AdjustHint,
    Language,
    LanguageChinese,
    LanguageEnglish,
    ToolScreenshot,
    ToolSave,
    ToolImport,
    ToolVideoPresenter,
    ToolFileExplorer,
    ToolUsbDrive,
    ToolQQ,
    ToolWeChat,
    ToolDingTalk,
    ToolFeishu,
    ToolBrowser,
    ToolRollCall,
    ToolFaceExtract,
    ToolOpenSettings,
    ToolOpenWhiteboard,
    ToolsPanelTooltip,
    FileExplorerThisPcTooltip,
    FileExplorerUsbTooltip,
};

// 当前界面语言。UI 在设置窗口里切换语言时修改这个全局值，再刷新各控件文本。
Language currentLanguage();
void setLanguage(Language language);

std::string_view text(Key key, Language language = Language::ChineseSimplified);

} // namespace lc::i18n

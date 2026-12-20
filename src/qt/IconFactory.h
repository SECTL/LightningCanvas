#pragma once

#include <QColor>
#include <QIcon>

namespace lc::qt {

enum class ToolIcon {
    Mouse,
    Lasso,
    Adjust,
    Pen,
    EraserArea,
    EraserLine,
    Clear,
    MathDraw,
    OpenFile,
    Tools,
    ExitWhiteboard,
    Hide,
    Undo,
    Redo,
    Previous,
    Next,
    Palette,
    Screenshot,
    Save,
    Import,
    VideoPresenter,
    FileExplorer,
    Usb,
    QQ,
    WeChat,
    DingTalk,
    Feishu,
    Browser,
    RollCall,
    FaceExtract,
    Settings,
    OpenWhiteboard,
};

QIcon makeIcon(ToolIcon icon, const QColor& color = QColor(31, 41, 55));
QIcon makePaletteIcon(const QColor& customBorder = QColor(203, 213, 225));
QIcon appIcon();

} // namespace lc::qt

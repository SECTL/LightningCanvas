#pragma once

#include "core/Tool.h"
#include "i18n/I18n.h"
#include "qt/WorkspaceMode.h"

#include <QColor>
#include <QPoint>
#include <QWidget>

#include <functional>
#include <string>
#include <vector>

class QFrame;
class QHideEvent;
class QLabel;
class QSlider;
class QShowEvent;
class QTimer;
class QToolButton;

namespace lc::qt {

class EraserOptionsWidget;
class PenOptionsWidget;

// 底部浮动的“主窗口”：下半部分是主按钮区，上半部分是当前工具选项 / 工具面板。
// 白板模式切换和翻页是另外两个独立窗口。本窗口无边框、置顶、不在任务栏显示；
// 按住左侧软件图标可以拖动。
class FloatingToolbar final : public QWidget {
public:
    explicit FloatingToolbar(QWidget* parent = nullptr);

    void setWorkspaceMode(WorkspaceMode mode);
    WorkspaceMode workspaceMode() const { return workspaceMode_; }

    void setActiveTool(core::Tool tool);
    void setHistoryState(bool canUndo, bool canRedo, bool canClear);
    void setPageInfo(int currentPage, int pageCount);
    void setCanvasMode(bool multiPage);
    void setPenState(const QColor& color, int opacity, int width);
    void setEraserWidth(int width);
    void retranslateUi();

    // 按当前屏幕和模式把工具栏放到默认位置。
    // 白板模式贴近屏幕底部；桌面模式往上让出任务栏高度。
    void placeDefault(bool whiteboardMode);

    // 把主窗口和两个独立控件窗口重新抬到覆盖层上方。
    void raiseFloatingWindows();

    std::function<void(core::Tool)> onToolSelected;
    std::function<void()> onUndoRequested;
    std::function<void()> onRedoRequested;
    std::function<void()> onClearRequested;
    std::function<void()> onMouseModeRequested;
    std::function<void()> onExitWhiteboardRequested;
    std::function<void()> onOpenWhiteboardRequested;
    std::function<void()> onOpenSettingsRequested;
    std::function<void(const QColor&)> onPenColorChanged;
    std::function<void(int)> onPenOpacityChanged;
    std::function<void(int)> onPenWidthChanged;
    std::function<void(int)> onEraserWidthChanged;
    std::function<void(bool)> onCanvasModeChanged;
    std::function<void()> onPreviousPageRequested;
    std::function<void()> onNextOrNewPageRequested;
    std::function<void(int)> onPageSelected;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    QToolButton* makeButton(
        const QString& text,
        const QString& objectName,
        bool checkable,
        const QString& tooltip = QString());
    QToolButton* makePageButton(
        const QString& objectName,
        const QString& tooltip,
        bool previous);
    QFrame* makeSeparator();

    void buildUi();
    void buildAuxiliaryWindows();
    void applyStyle();
    void updateVisibility();
    void updateAuxiliaryWindows();
    void positionAuxiliaryWindows();
    void updateToolUi();
    void updateModeLabelStyles();
    void updateToolButtonIcons();
    void refreshGeometry();
    void showPageMenu();
    void finishDrag();
    void buildToolsPanel();
    void setToolsPanelVisible(bool visible);
    void refreshRemovableDrive();
    void updateFileExplorerButton();

    WorkspaceMode workspaceMode_ = WorkspaceMode::Whiteboard;
    core::Tool activeTool_ = core::Tool::Pen;
    bool multiPage_ = false;
    int currentPage_ = 0;
    int pageCount_ = 1;

    QFrame* card_ = nullptr;
    QWidget* upperSection_ = nullptr;
    QWidget* modeWindow_ = nullptr;
    QWidget* pageWindow_ = nullptr;
    QFrame* modeCard_ = nullptr;
    QFrame* pageCard_ = nullptr;
    QWidget* toolsPanel_ = nullptr;
    QFrame* sectionDivider_ = nullptr;
    QLabel* singlePageLabel_ = nullptr;
    QLabel* multiPageLabel_ = nullptr;
    QSlider* modeSlider_ = nullptr;
    QToolButton* previousPageButton_ = nullptr;
    QToolButton* pageButton_ = nullptr;
    QToolButton* nextPageButton_ = nullptr;

    PenOptionsWidget* penOptions_ = nullptr;
    EraserOptionsWidget* eraserOptions_ = nullptr;
    QLabel* adjustHint_ = nullptr;

    QToolButton* appIconButton_ = nullptr;
    QToolButton* mouseButton_ = nullptr;
    QToolButton* lassoButton_ = nullptr;
    QToolButton* adjustButton_ = nullptr;
    QToolButton* penButton_ = nullptr;
    QToolButton* areaButton_ = nullptr;
    QToolButton* lineButton_ = nullptr;
    QToolButton* clearButton_ = nullptr;
    QToolButton* undoButton_ = nullptr;
    QToolButton* redoButton_ = nullptr;
    QToolButton* mathButton_ = nullptr;
    QToolButton* openFileButton_ = nullptr;
    QToolButton* openWhiteboardButton_ = nullptr;
    QToolButton* fileExplorerButton_ = nullptr;
    QToolButton* toolsButton_ = nullptr;
    QToolButton* exitButton_ = nullptr;
    QToolButton* hideButton_ = nullptr;
    QTimer* removableDriveTimer_ = nullptr;

    struct ToolsPanelEntry {
        QToolButton* button = nullptr;
        i18n::Key labelKey = i18n::Key::ToolScreenshot;
    };
    std::vector<ToolsPanelEntry> toolsPanelEntries_;
    std::string removableDriveRoot_;
    bool toolsPanelVisible_ = false;

    bool dragging_ = false;
    bool hasPositionAnchor_ = false;
    QPoint dragStartGlobal_;
    QPoint dragStartWindow_;
    int positionAnchorCenterX_ = 0;
    int positionAnchorBottom_ = 0;
};

} // namespace lc::qt

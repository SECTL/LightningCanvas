#pragma once

#include "core/Brush.h"
#include "core/Tool.h"
#include "i18n/I18n.h"
#include "qt/WorkspaceMode.h"

#include <QColor>
#include <QObject>

#include <memory>

class QAction;
class QComboBox;
class QDialog;
class QEvent;
class QLabel;
class QMenu;
class QPushButton;
class QSystemTrayIcon;

namespace lc::qt {

class FloatingToolbar;
class WhiteboardWindow;

// 应用装配：白板 / 透明桌面覆盖层 + 浮动工具栏 + 托盘。
// 这里只保存全局状态（工具、画笔、多页模式），再把状态同步到各个页面。
class AppController final : public QObject {
public:
    explicit AppController(QObject* parent = nullptr);
    ~AppController() override;

    void start();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    core::Brush currentBrush() const;
    void applySettingsToAllPages();
    void refreshToolbar();
    void handlePageChanged();
    void handleCurrentCanvasStateChanged();
    void selectTool(core::Tool tool);
    void setWorkspaceMode(WorkspaceMode mode);
    void showWhiteboardMode();
    void createTray();
    void showSettings();
    void setLanguage(i18n::Language language);
    void retranslateTray();
    void retranslateSettings();

    std::unique_ptr<WhiteboardWindow> whiteboard_;
    std::unique_ptr<FloatingToolbar> toolbar_;
    QSystemTrayIcon* tray_ = nullptr;
    QMenu* trayMenu_ = nullptr;
    QAction* trayToggleAction_ = nullptr;
    QAction* trayWhiteboardAction_ = nullptr;
    QAction* traySettingsAction_ = nullptr;
    QAction* trayQuitAction_ = nullptr;
    QDialog* settingsDialog_ = nullptr;
    QLabel* languageLabel_ = nullptr;
    QComboBox* languageCombo_ = nullptr;
    QLabel* settingsHintLabel_ = nullptr;
    QPushButton* settingsCloseButton_ = nullptr;

    WorkspaceMode workspaceMode_ = WorkspaceMode::Whiteboard;
    core::Tool tool_ = core::Tool::Pen;
    QColor penColor_ = QColor(0, 0, 0);
    int penOpacity_ = 100;
    int penWidth_ = 3;
    int eraserWidth_ = 24;
    bool multiPage_ = false;
    bool applyingSettings_ = false;
};

} // namespace lc::qt

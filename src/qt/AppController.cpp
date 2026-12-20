#include "qt/AppController.h"

#include "qt/CanvasWidget.h"
#include "qt/FloatingToolbar.h"
#include "qt/IconFactory.h"
#include "qt/QtI18n.h"
#include "qt/WhiteboardWindow.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace lc::qt {

AppController::AppController(QObject* parent)
    : QObject(parent)
    , whiteboard_(std::make_unique<WhiteboardWindow>())
    , toolbar_(std::make_unique<FloatingToolbar>()) {
    // 白板、批注栏和两个白板控件窗口都是置顶窗口。鼠标 / 触摸落进白板时，
    // Windows 会把白板抬到它们上面；因此从应用级事件过滤器里重新抬回来。
    if (qApp != nullptr) {
        qApp->installEventFilter(this);
    }

    whiteboard_->onPageChanged = [this]() {
        handlePageChanged();
    };
    whiteboard_->onCurrentCanvasStateChanged = [this]() {
        handleCurrentCanvasStateChanged();
    };

    toolbar_->onToolSelected = [this](core::Tool tool) {
        selectTool(tool);
    };
    toolbar_->onUndoRequested = [this]() {
        if (CanvasWidget* canvas = whiteboard_->currentCanvas()) {
            (void)canvas->undo();
        }
    };
    toolbar_->onRedoRequested = [this]() {
        if (CanvasWidget* canvas = whiteboard_->currentCanvas()) {
            (void)canvas->redo();
        }
    };
    toolbar_->onClearRequested = [this]() {
        if (CanvasWidget* canvas = whiteboard_->currentCanvas()) {
            (void)canvas->clearDocument();
        }
    };
    toolbar_->onMouseModeRequested = [this]() {
        if (workspaceMode_ == WorkspaceMode::DesktopAnnotating) {
            setWorkspaceMode(WorkspaceMode::DesktopPointer);
        }
    };
    toolbar_->onExitWhiteboardRequested = [this]() {
        if (workspaceMode_ == WorkspaceMode::Whiteboard) {
            setWorkspaceMode(WorkspaceMode::DesktopPointer);
        }
    };
    toolbar_->onOpenWhiteboardRequested = [this]() {
        showWhiteboardMode();
    };
    toolbar_->onOpenSettingsRequested = [this]() {
        showSettings();
    };
    toolbar_->onPenColorChanged = [this](const QColor& color) {
        penColor_ = color;
        applySettingsToAllPages();
    };
    toolbar_->onPenOpacityChanged = [this](int opacity) {
        penOpacity_ = opacity;
        applySettingsToAllPages();
    };
    toolbar_->onPenWidthChanged = [this](int width) {
        penWidth_ = width;
        applySettingsToAllPages();
    };
    toolbar_->onEraserWidthChanged = [this](int width) {
        eraserWidth_ = width;
        applySettingsToAllPages();
    };
    toolbar_->onCanvasModeChanged = [this](bool multiPage) {
        multiPage_ = multiPage;
        toolbar_->setCanvasMode(multiPage_);
        applySettingsToAllPages();
    };
    toolbar_->onPreviousPageRequested = [this]() {
        (void)whiteboard_->previousPage();
    };
    toolbar_->onNextOrNewPageRequested = [this]() {
        (void)whiteboard_->nextOrCreatePage();
    };
    toolbar_->onPageSelected = [this](int index) {
        (void)whiteboard_->selectPage(index);
    };
}

AppController::~AppController() {
    if (qApp != nullptr) {
        qApp->removeEventFilter(this);
    }
    if (tray_) {
        tray_->hide();
        tray_->setContextMenu(nullptr);
    }
}

void AppController::start() {
    applySettingsToAllPages();
    toolbar_->setWorkspaceMode(WorkspaceMode::Whiteboard);
    toolbar_->setCanvasMode(false);
    toolbar_->setPageInfo(0, 1);

    whiteboard_->show();
    whiteboard_->raise();
    whiteboard_->activateWindow();
    whiteboard_->setDesktopOverlay(false, false);

    toolbar_->show();
    toolbar_->raiseFloatingWindows();
    toolbar_->placeDefault(true);

    if (CanvasWidget* canvas = whiteboard_->currentCanvas()) {
        canvas->setFocus();
    }
    refreshToolbar();
    createTray();
}

core::Brush AppController::currentBrush() const {
    const int alpha = std::clamp(
        static_cast<int>(std::lround(static_cast<double>(penOpacity_) * 255.0 / 100.0)),
        0,
        255);
    core::Brush brush;
    brush.color.r = static_cast<std::uint8_t>(std::clamp(penColor_.red(), 0, 255));
    brush.color.g = static_cast<std::uint8_t>(std::clamp(penColor_.green(), 0, 255));
    brush.color.b = static_cast<std::uint8_t>(std::clamp(penColor_.blue(), 0, 255));
    brush.color.a = static_cast<std::uint8_t>(alpha);
    brush.width = static_cast<double>(penWidth_);
    return brush;
}

void AppController::applySettingsToAllPages() {
    applyingSettings_ = true;
    const core::Brush brush = currentBrush();
    whiteboard_->forEachCanvas([this, &brush](CanvasWidget* canvas) {
        canvas->setBrush(brush);
        canvas->setTool(tool_);
        canvas->setEraserWidthScreen(static_cast<double>(eraserWidth_));
        canvas->setMultiFingerWrite(multiPage_);
    });
    applyingSettings_ = false;
}

void AppController::refreshToolbar() {
    CanvasWidget* canvas = whiteboard_->currentCanvas();
    if (canvas == nullptr) {
        return;
    }

    toolbar_->setActiveTool(tool_);
    toolbar_->setHistoryState(
        canvas->canUndo(),
        canvas->canRedo(),
        canvas->hasCommittedStrokes());
    toolbar_->setPageInfo(
        whiteboard_->currentPageIndex(),
        whiteboard_->pageCount());
    toolbar_->setPenState(penColor_, penOpacity_, penWidth_);
    toolbar_->setEraserWidth(eraserWidth_);
}

void AppController::handlePageChanged() {
    applySettingsToAllPages();
    refreshToolbar();
}

void AppController::handleCurrentCanvasStateChanged() {
    if (!applyingSettings_) {
        refreshToolbar();
    }
}

void AppController::selectTool(core::Tool tool) {
    if (workspaceMode_ == WorkspaceMode::DesktopPointer) {
        tool_ = tool;
        setWorkspaceMode(WorkspaceMode::DesktopAnnotating);
        return;
    }

    tool_ = tool;
    applySettingsToAllPages();
    refreshToolbar();
}

void AppController::setWorkspaceMode(WorkspaceMode mode) {
    workspaceMode_ = mode;
    toolbar_->setWorkspaceMode(mode);

    if (!whiteboard_->isVisible()) {
        whiteboard_->show();
    }
    whiteboard_->setDesktopOverlay(
        mode != WorkspaceMode::Whiteboard,
        mode == WorkspaceMode::DesktopPointer);
    if (mode != WorkspaceMode::DesktopPointer) {
        whiteboard_->raise();
        whiteboard_->activateWindow();
        if (CanvasWidget* canvas = whiteboard_->currentCanvas()) {
            canvas->setFocus();
        }
    }

    applySettingsToAllPages();
    refreshToolbar();
    toolbar_->placeDefault(mode == WorkspaceMode::Whiteboard);
    toolbar_->raiseFloatingWindows();
}

bool AppController::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress
        || event->type() == QEvent::MouseButtonDblClick
        || event->type() == QEvent::TouchBegin
        || event->type() == QEvent::TabletPress
        || event->type() == QEvent::Wheel) {
        auto* widget = qobject_cast<QWidget*>(watched);
        if (widget != nullptr
            && (widget == whiteboard_.get() || whiteboard_->isAncestorOf(widget))) {
            toolbar_->raiseFloatingWindows();
        }
    } else if (watched == whiteboard_.get()
               && event->type() == QEvent::WindowActivate) {
        // 白板被激活后，把批注栏和两个独立控件窗口重新抬到它上面。
        toolbar_->raiseFloatingWindows();
    }
    return QObject::eventFilter(watched, event);
}

void AppController::showWhiteboardMode() {
    if (!toolbar_->isVisible()) {
        toolbar_->show();
    }
    if (workspaceMode_ != WorkspaceMode::Whiteboard) {
        setWorkspaceMode(WorkspaceMode::Whiteboard);
    } else {
        whiteboard_->show();
        whiteboard_->raise();
        whiteboard_->activateWindow();
        whiteboard_->setDesktopOverlay(false, false);
        if (CanvasWidget* canvas = whiteboard_->currentCanvas()) {
            canvas->setFocus();
        }
        toolbar_->placeDefault(true);
    }
    toolbar_->raiseFloatingWindows();
}

void AppController::createTray() {
    if (tray_ != nullptr) {
        return;
    }

    tray_ = new QSystemTrayIcon(this);
    tray_->setIcon(appIcon());
    tray_->setToolTip(uiText(i18n::Key::MainWindowTitle));

    trayMenu_ = new QMenu(toolbar_.get());
    trayMenu_->setWindowFlag(Qt::WindowStaysOnTopHint, true);
    trayToggleAction_ = trayMenu_->addAction(
        uiText(i18n::Key::ToggleMainWindow));
    connect(trayToggleAction_, &QAction::triggered, this, [this]() {
        if (toolbar_->isVisible()) {
            toolbar_->hide();
        } else {
            toolbar_->show();
            toolbar_->raiseFloatingWindows();
        }
    });

    trayWhiteboardAction_ = trayMenu_->addAction(
        uiText(i18n::Key::WhiteboardMode));
    connect(trayWhiteboardAction_, &QAction::triggered, this, [this]() {
        showWhiteboardMode();
    });

    trayMenu_->addSeparator();

    traySettingsAction_ = trayMenu_->addAction(uiText(i18n::Key::Settings));
    connect(traySettingsAction_, &QAction::triggered, this, [this]() {
        showSettings();
    });

    trayQuitAction_ = trayMenu_->addAction(uiText(i18n::Key::Quit));
    connect(trayQuitAction_, &QAction::triggered, this, []() {
        QApplication::quit();
    });

    tray_->setContextMenu(trayMenu_);
    // Windows 11 会把新图标收进溢出区；这里不再以 isSystemTrayAvailable()
    // 作为唯一门限，并在事件循环启动后重试一次，避免资源管理器尚未就绪时漏掉图标。
    tray_->show();
    QTimer::singleShot(0, this, [this]() {
        if (tray_ != nullptr) {
            tray_->show();
        }
    });
    QTimer::singleShot(1200, this, [this]() {
        if (tray_ != nullptr && !tray_->isVisible()) {
            tray_->show();
        }
    });
}

void AppController::showSettings() {
    if (settingsDialog_ == nullptr) {
        settingsDialog_ = new QDialog(toolbar_.get());
        settingsDialog_->setObjectName(QStringLiteral("settingsDialog"));
        settingsDialog_->setWindowTitle(uiText(i18n::Key::Settings));
        settingsDialog_->setWindowIcon(appIcon());
        settingsDialog_->setModal(false);
        settingsDialog_->setMinimumWidth(360);
        settingsDialog_->setWindowFlag(Qt::WindowStaysOnTopHint, true);
        settingsDialog_->setAttribute(Qt::WA_StyledBackground, true);
        settingsDialog_->setStyleSheet(QStringLiteral(R"(
            #settingsDialog {
                background-color: #F8FAFC;
            }
            QLabel {
                color: #1F2937;
                font-size: 10pt;
            }
            QComboBox {
                background-color: #FFFFFF;
                border: 1px solid #CBD5E1;
                border-radius: 6px;
                padding: 4px 8px;
                color: #1F2937;
                min-width: 130px;
            }
            QPushButton {
                background-color: #2563EB;
                color: #FFFFFF;
                border: none;
                border-radius: 7px;
                padding: 6px 18px;
                font-size: 9.5pt;
            }
            QPushButton:hover {
                background-color: #1D4ED8;
            }
        )"));

        auto* layout = new QVBoxLayout(settingsDialog_);
        layout->setContentsMargins(20, 18, 20, 16);
        layout->setSpacing(16);

        auto* languageRow = new QHBoxLayout();
        languageLabel_ = new QLabel(uiText(i18n::Key::Language), settingsDialog_);
        languageCombo_ = new QComboBox(settingsDialog_);
        languageCombo_->setObjectName(QStringLiteral("languageCombo"));
        languageCombo_->addItem(
            uiText(i18n::Key::LanguageChinese),
            static_cast<int>(i18n::Language::ChineseSimplified));
        languageCombo_->addItem(
            uiText(i18n::Key::LanguageEnglish),
            static_cast<int>(i18n::Language::English));
        languageCombo_->setCurrentIndex(
            i18n::currentLanguage() == i18n::Language::English ? 1 : 0);
        connect(
            languageCombo_,
            qOverload<int>(&QComboBox::currentIndexChanged),
            this,
            [this](int index) {
                const int value = languageCombo_->itemData(index).toInt();
                setLanguage(
                    value == static_cast<int>(i18n::Language::English)
                        ? i18n::Language::English
                        : i18n::Language::ChineseSimplified);
            });
        languageRow->addWidget(languageLabel_);
        languageRow->addStretch(1);
        languageRow->addWidget(languageCombo_);
        layout->addLayout(languageRow);

        settingsHintLabel_ = new QLabel(
            uiText(i18n::Key::SettingsPlaceholder),
            settingsDialog_);
        settingsHintLabel_->setWordWrap(true);
        settingsHintLabel_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        layout->addWidget(settingsHintLabel_);

        settingsCloseButton_ = new QPushButton(
            uiText(i18n::Key::Close),
            settingsDialog_);
        settingsCloseButton_->setDefault(true);
        settingsCloseButton_->setFocusPolicy(Qt::NoFocus);
        connect(
            settingsCloseButton_,
            &QPushButton::clicked,
            settingsDialog_,
            &QDialog::accept);

        auto* buttonLayout = new QHBoxLayout();
        buttonLayout->addStretch(1);
        buttonLayout->addWidget(settingsCloseButton_);
        layout->addLayout(buttonLayout);

        settingsDialog_->adjustSize();
    }

    settingsDialog_->show();
    settingsDialog_->raise();
    settingsDialog_->activateWindow();
}

void AppController::setLanguage(i18n::Language language) {
    i18n::setLanguage(language);
    toolbar_->retranslateUi();
    whiteboard_->retranslateUi();
    toolbar_->raiseFloatingWindows();
    retranslateTray();
    retranslateSettings();
}

void AppController::retranslateTray() {
    if (trayToggleAction_ != nullptr) {
        trayToggleAction_->setText(uiText(i18n::Key::ToggleMainWindow));
    }
    if (trayWhiteboardAction_ != nullptr) {
        trayWhiteboardAction_->setText(uiText(i18n::Key::WhiteboardMode));
    }
    if (traySettingsAction_ != nullptr) {
        traySettingsAction_->setText(uiText(i18n::Key::Settings));
    }
    if (trayQuitAction_ != nullptr) {
        trayQuitAction_->setText(uiText(i18n::Key::Quit));
    }
    if (tray_ != nullptr) {
        tray_->setToolTip(uiText(i18n::Key::MainWindowTitle));
    }
}

void AppController::retranslateSettings() {
    if (settingsDialog_ == nullptr) {
        return;
    }
    settingsDialog_->setWindowTitle(uiText(i18n::Key::Settings));
    if (languageLabel_ != nullptr) {
        languageLabel_->setText(uiText(i18n::Key::Language));
    }
    if (languageCombo_ != nullptr) {
        const QSignalBlocker blocker(languageCombo_);
        languageCombo_->setItemText(0, uiText(i18n::Key::LanguageChinese));
        languageCombo_->setItemText(1, uiText(i18n::Key::LanguageEnglish));
        languageCombo_->setCurrentIndex(
            i18n::currentLanguage() == i18n::Language::English ? 1 : 0);
    }
    if (settingsHintLabel_ != nullptr) {
        settingsHintLabel_->setText(uiText(i18n::Key::SettingsPlaceholder));
    }
    if (settingsCloseButton_ != nullptr) {
        settingsCloseButton_->setText(uiText(i18n::Key::Close));
    }
    settingsDialog_->adjustSize();
}

} // namespace lc::qt

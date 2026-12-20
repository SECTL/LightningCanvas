#include "qt/FloatingToolbar.h"

#include "qt/EraserOptionsWidget.h"
#include "qt/IconFactory.h"
#include "qt/PenOptionsWidget.h"
#include "qt/QtI18n.h"

#include "platform/FileExplorer.h"

#include <QAction>
#include <QEvent>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QScreen>
#include <QShortcut>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSlider>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

namespace lc::qt {
namespace {

const QColor kNormalIconColor(31, 41, 55);
const QColor kActiveIconColor(37, 99, 235);
const QColor kClearIconColor(220, 38, 38);
const QColor kPageIconColor(71, 85, 105);

} // namespace

FloatingToolbar::FloatingToolbar(QWidget* parent)
    : QWidget(parent) {
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    setWindowTitle(uiText(i18n::Key::MainWindowTitle));
    setWindowIcon(appIcon());
    setFocusPolicy(Qt::NoFocus);
    setObjectName(QStringLiteral("floatingToolbar"));

    buildUi();
    applyStyle();
    removableDriveTimer_ = new QTimer(this);
    removableDriveTimer_->setInterval(1200);
    connect(
        removableDriveTimer_,
        &QTimer::timeout,
        this,
        &FloatingToolbar::refreshRemovableDrive);
    removableDriveTimer_->start();
    refreshRemovableDrive();
    updateVisibility();
    updateToolUi();
    updateModeLabelStyles();
    setPageInfo(0, 1);
    setCanvasMode(false);
    setActiveTool(core::Tool::Pen);
}

QToolButton* FloatingToolbar::makeButton(
    const QString& text,
    const QString& objectName,
    bool checkable,
    const QString& tooltip) {
    auto* button = new QToolButton(card_);
    button->setText(text);
    button->setObjectName(objectName);
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    button->setIconSize(QSize(26, 26));
    button->setCheckable(checkable);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumWidth(44);
    button->setMinimumHeight(46);
    if (!tooltip.isEmpty()) {
        button->setToolTip(tooltip);
    }
    return button;
}

QToolButton* FloatingToolbar::makePageButton(
    const QString& objectName,
    const QString& tooltip,
    bool previous) {
    auto* button = new QToolButton(pageCard_);
    button->setObjectName(objectName);
    button->setIcon(makeIcon(
        previous ? ToolIcon::Previous : ToolIcon::Next,
        kPageIconColor));
    button->setIconSize(QSize(18, 18));
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setCursor(Qt::PointingHandCursor);
    button->setToolTip(tooltip);
    button->setFixedSize(28, 28);
    return button;
}

QFrame* FloatingToolbar::makeSeparator() {
    auto* separator = new QFrame(card_);
    separator->setFrameShape(QFrame::NoFrame);
    separator->setFixedSize(1, 28);
    separator->setStyleSheet(QStringLiteral("background-color: #DCE3EC;"));
    return separator;
}

void FloatingToolbar::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    card_ = new QFrame(this);
    card_->setObjectName(QStringLiteral("toolbarCard"));
    card_->setAttribute(Qt::WA_StyledBackground, true);
    root->addWidget(card_);

    auto* cardLayout = new QVBoxLayout(card_);
    cardLayout->setContentsMargins(12, 8, 12, 8);
    cardLayout->setSpacing(6);

    upperSection_ = new QWidget(card_);
    auto* upperLayout = new QVBoxLayout(upperSection_);
    upperLayout->setContentsMargins(0, 0, 0, 0);
    upperLayout->setSpacing(4);

    auto* optionsHost = new QWidget(upperSection_);
    auto* optionsLayout = new QHBoxLayout(optionsHost);
    optionsLayout->setContentsMargins(0, 0, 0, 0);
    optionsLayout->setSpacing(0);

    penOptions_ = new PenOptionsWidget(optionsHost);
    penOptions_->setObjectName(QStringLiteral("penOptions"));
    eraserOptions_ = new EraserOptionsWidget(optionsHost);
    eraserOptions_->setObjectName(QStringLiteral("eraserOptions"));
    adjustHint_ = new QLabel(uiText(i18n::Key::AdjustHint), optionsHost);
    adjustHint_->setObjectName(QStringLiteral("adjustOptions"));
    adjustHint_->setAlignment(Qt::AlignCenter);
    toolsPanel_ = new QWidget(optionsHost);
    toolsPanel_->setObjectName(QStringLiteral("toolsPanel"));
    buildToolsPanel();
    optionsLayout->addStretch(1);
    optionsLayout->addWidget(penOptions_);
    optionsLayout->addWidget(eraserOptions_);
    optionsLayout->addWidget(adjustHint_);
    optionsLayout->addWidget(toolsPanel_);
    optionsLayout->addStretch(1);

    penOptions_->onColorChanged = [this](const QColor& color) {
        if (onPenColorChanged) {
            onPenColorChanged(color);
        }
    };
    penOptions_->onOpacityChanged = [this](int opacity) {
        if (onPenOpacityChanged) {
            onPenOpacityChanged(opacity);
        }
    };
    penOptions_->onWidthChanged = [this](int width) {
        if (onPenWidthChanged) {
            onPenWidthChanged(width);
        }
    };
    eraserOptions_->onWidthChanged = [this](int width) {
        if (onEraserWidthChanged) {
            onEraserWidthChanged(width);
        }
    };
    eraserOptions_->onModeSelected = [this](core::Tool tool) {
        if (onToolSelected) {
            onToolSelected(tool);
        }
    };
    eraserOptions_->onClearRequested = [this]() {
        if (onClearRequested) {
            onClearRequested();
        }
    };

    buildAuxiliaryWindows();

    upperLayout->addWidget(optionsHost);
    cardLayout->addWidget(upperSection_);

    sectionDivider_ = new QFrame(card_);
    sectionDivider_->setObjectName(QStringLiteral("sectionDivider"));
    sectionDivider_->setFrameShape(QFrame::NoFrame);
    sectionDivider_->setFixedHeight(1);
    sectionDivider_->setStyleSheet(QStringLiteral("background-color: #E4E9F0;"));
    cardLayout->addWidget(sectionDivider_);

    auto* lowerLayout = new QHBoxLayout();
    lowerLayout->setContentsMargins(0, 0, 0, 0);
    lowerLayout->setSpacing(2);
    lowerLayout->addStretch(1);

    appIconButton_ = new QToolButton(card_);
    appIconButton_->setObjectName(QStringLiteral("toolAppIcon"));
    appIconButton_->setIcon(appIcon());
    appIconButton_->setIconSize(QSize(32, 32));
    appIconButton_->setToolButtonStyle(Qt::ToolButtonIconOnly);
    appIconButton_->setAutoRaise(true);
    appIconButton_->setFocusPolicy(Qt::NoFocus);
    appIconButton_->setToolTip(uiText(i18n::Key::DragToolbarTooltip));
    appIconButton_->setCursor(Qt::OpenHandCursor);
    appIconButton_->setFixedSize(40, 46);
    appIconButton_->installEventFilter(this);
    lowerLayout->addWidget(appIconButton_, 0, Qt::AlignVCenter);
    lowerLayout->addWidget(makeSeparator(), 0, Qt::AlignVCenter);

    mouseButton_ = makeButton(
        uiText(i18n::Key::ToolMouse),
        QStringLiteral("toolMouse"),
        false,
        uiText(i18n::Key::DesktopPointerTooltip));
    lassoButton_ = makeButton(
        uiText(i18n::Key::ToolLasso),
        QStringLiteral("toolLasso"),
        false,
        uiText(i18n::Key::PlaceholderTooltip));
    adjustButton_ = makeButton(
        uiText(i18n::Key::ToolAdjust),
        QStringLiteral("toolAdjust"),
        true,
        uiText(i18n::Key::AdjustHint));
    penButton_ = makeButton(
        uiText(i18n::Key::ToolPen),
        QStringLiteral("toolPen"),
        true);
    areaButton_ = makeButton(
        uiText(i18n::Key::EraserArea),
        QStringLiteral("toolEraserArea"),
        true);
    lineButton_ = makeButton(
        uiText(i18n::Key::EraserLine),
        QStringLiteral("toolEraserLine"),
        true);
    clearButton_ = makeButton(
        uiText(i18n::Key::Clear),
        QStringLiteral("toolClear"),
        false);
    undoButton_ = makeButton(
        uiText(i18n::Key::Undo),
        QStringLiteral("toolUndo"),
        false);
    redoButton_ = makeButton(
        uiText(i18n::Key::Redo),
        QStringLiteral("toolRedo"),
        false);
    mathButton_ = makeButton(
        uiText(i18n::Key::ToolMathDraw),
        QStringLiteral("toolMath"),
        false,
        uiText(i18n::Key::PlaceholderTooltip));
    openFileButton_ = makeButton(
        uiText(i18n::Key::ToolOpenFile),
        QStringLiteral("toolOpenFile"),
        false,
        uiText(i18n::Key::PlaceholderTooltip));
    openWhiteboardButton_ = makeButton(
        uiText(i18n::Key::ToolOpenWhiteboard),
        QStringLiteral("toolOpenWhiteboard"),
        false,
        uiText(i18n::Key::ToolOpenWhiteboard));
    toolsButton_ = makeButton(
        uiText(i18n::Key::ToolTools),
        QStringLiteral("toolTools"),
        true,
        uiText(i18n::Key::ToolsPanelTooltip));
    exitButton_ = makeButton(
        uiText(i18n::Key::ToolExitWhiteboard),
        QStringLiteral("toolExitWhiteboard"),
        false,
        uiText(i18n::Key::ExitWhiteboardTooltip));
    hideButton_ = makeButton(
        uiText(i18n::Key::ToolHide),
        QStringLiteral("toolHide"),
        false,
        uiText(i18n::Key::PlaceholderTooltip));

    lowerLayout->addWidget(mouseButton_);
    lowerLayout->addWidget(lassoButton_);
    lowerLayout->addWidget(adjustButton_);
    lowerLayout->addWidget(penButton_);
    lowerLayout->addWidget(areaButton_);
    lowerLayout->addWidget(lineButton_);
    lowerLayout->addWidget(clearButton_);
    lowerLayout->addWidget(undoButton_);
    lowerLayout->addWidget(redoButton_);
    lowerLayout->addWidget(makeSeparator(), 0, Qt::AlignVCenter);
    lowerLayout->addWidget(mathButton_);
    lowerLayout->addWidget(openFileButton_);
    lowerLayout->addWidget(openWhiteboardButton_);
    lowerLayout->addWidget(toolsButton_);
    lowerLayout->addWidget(makeSeparator(), 0, Qt::AlignVCenter);
    lowerLayout->addWidget(exitButton_);
    lowerLayout->addWidget(hideButton_);
    lowerLayout->addStretch(1);
    cardLayout->addLayout(lowerLayout);

    mouseButton_->setIcon(makeIcon(ToolIcon::Mouse, kNormalIconColor));
    lassoButton_->setIcon(makeIcon(ToolIcon::Lasso, kNormalIconColor));
    adjustButton_->setIcon(makeIcon(ToolIcon::Adjust, kNormalIconColor));
    clearButton_->setIcon(makeIcon(ToolIcon::Clear, kClearIconColor));
    undoButton_->setIcon(makeIcon(ToolIcon::Undo, kNormalIconColor));
    redoButton_->setIcon(makeIcon(ToolIcon::Redo, kNormalIconColor));
    mathButton_->setIcon(makeIcon(ToolIcon::MathDraw, kNormalIconColor));
    openFileButton_->setIcon(makeIcon(ToolIcon::OpenFile, kNormalIconColor));
    openWhiteboardButton_->setIcon(makeIcon(ToolIcon::OpenWhiteboard, kNormalIconColor));
    toolsButton_->setIcon(makeIcon(ToolIcon::Tools, kNormalIconColor));
    exitButton_->setIcon(makeIcon(ToolIcon::ExitWhiteboard, kNormalIconColor));
    hideButton_->setIcon(makeIcon(ToolIcon::Hide, kNormalIconColor));

    connect(mouseButton_, &QToolButton::clicked, this, [this]() {
        setToolsPanelVisible(false);
        if (onMouseModeRequested) {
            onMouseModeRequested();
        }
    });
    connect(penButton_, &QToolButton::clicked, this, [this]() {
        setToolsPanelVisible(false);
        if (onToolSelected) {
            onToolSelected(core::Tool::Pen);
        }
    });
    connect(adjustButton_, &QToolButton::clicked, this, [this]() {
        setToolsPanelVisible(false);
        if (onToolSelected) {
            onToolSelected(core::Tool::Adjust);
        }
    });
    connect(areaButton_, &QToolButton::clicked, this, [this]() {
        setToolsPanelVisible(false);
        if (onToolSelected) {
            onToolSelected(core::Tool::EraserArea);
        }
    });
    connect(lineButton_, &QToolButton::clicked, this, [this]() {
        setToolsPanelVisible(false);
        if (onToolSelected) {
            onToolSelected(core::Tool::EraserLine);
        }
    });
    connect(clearButton_, &QToolButton::clicked, this, [this]() {
        if (onClearRequested) {
            onClearRequested();
        }
    });
    connect(undoButton_, &QToolButton::clicked, this, [this]() {
        if (onUndoRequested) {
            onUndoRequested();
        }
    });
    connect(redoButton_, &QToolButton::clicked, this, [this]() {
        if (onRedoRequested) {
            onRedoRequested();
        }
    });
    connect(exitButton_, &QToolButton::clicked, this, [this]() {
        setToolsPanelVisible(false);
        if (onExitWhiteboardRequested) {
            onExitWhiteboardRequested();
        }
    });
    connect(openWhiteboardButton_, &QToolButton::clicked, this, [this]() {
        setToolsPanelVisible(false);
        if (onOpenWhiteboardRequested) {
            onOpenWhiteboardRequested();
        }
    });
    connect(toolsButton_, &QToolButton::clicked, this, [this](bool checked) {
        setToolsPanelVisible(checked);
    });
    connect(previousPageButton_, &QToolButton::clicked, this, [this]() {
        if (onPreviousPageRequested) {
            onPreviousPageRequested();
        }
    });
    connect(nextPageButton_, &QToolButton::clicked, this, [this]() {
        if (onNextOrNewPageRequested) {
            onNextOrNewPageRequested();
        }
    });
    connect(pageButton_, &QToolButton::clicked, this, [this]() {
        showPageMenu();
    });
    connect(modeSlider_, &QSlider::valueChanged, this, [this](int value) {
        if (onCanvasModeChanged) {
            onCanvasModeChanged(value != 0);
        }
    });

    // 工具栏窗口成为活动窗口时，也保留撤销 / 重做快捷键。
    auto* undoShortcut = new QShortcut(QKeySequence::Undo, this);
    undoShortcut->setContext(Qt::WindowShortcut);
    connect(undoShortcut, &QShortcut::activated, this, [this]() {
        if (onUndoRequested) {
            onUndoRequested();
        }
    });
    auto* redoShortcut = new QShortcut(QKeySequence::Redo, this);
    redoShortcut->setContext(Qt::WindowShortcut);
    connect(redoShortcut, &QShortcut::activated, this, [this]() {
        if (onRedoRequested) {
            onRedoRequested();
        }
    });
}

void FloatingToolbar::buildAuxiliaryWindows() {
    auto createWindow = [this](const QString& objectName) {
        auto* window = new QWidget(this);
        window->setObjectName(objectName);
        window->setWindowFlags(
            Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
        window->setAttribute(Qt::WA_TranslucentBackground, true);
        window->setAttribute(Qt::WA_ShowWithoutActivating, true);
        window->setWindowTitle(uiText(i18n::Key::MainWindowTitle));
        window->setWindowIcon(appIcon());
        window->setFocusPolicy(Qt::NoFocus);
        return window;
    };
    auto createCard = [](QWidget* window, const QString& objectName) {
        auto* root = new QVBoxLayout(window);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);
        auto* card = new QFrame(window);
        card->setObjectName(objectName);
        card->setAttribute(Qt::WA_StyledBackground, true);
        root->addWidget(card);
        return card;
    };

    // 白板模式切换：左下角独立窗口。
    modeWindow_ = createWindow(QStringLiteral("modeWindow"));
    modeCard_ = createCard(modeWindow_, QStringLiteral("modeCard"));
    auto* modeLayout = new QHBoxLayout(modeCard_);
    modeLayout->setContentsMargins(10, 7, 10, 7);
    modeLayout->setSpacing(6);
    modeCard_->setMinimumHeight(48);
    singlePageLabel_ = new QLabel(uiText(i18n::Key::ModeSinglePage), modeCard_);
    singlePageLabel_->setObjectName(QStringLiteral("singlePageModeLabel"));
    multiPageLabel_ = new QLabel(uiText(i18n::Key::ModeMultiPage), modeCard_);
    multiPageLabel_->setObjectName(QStringLiteral("multiPageModeLabel"));
    modeSlider_ = new QSlider(Qt::Horizontal, modeCard_);
    modeSlider_->setObjectName(QStringLiteral("canvasModeSlider"));
    modeSlider_->setRange(0, 1);
    modeSlider_->setSingleStep(1);
    modeSlider_->setPageStep(1);
    modeSlider_->setFocusPolicy(Qt::NoFocus);
    modeSlider_->setMinimumWidth(110);
    modeSlider_->setMaximumWidth(180);
    modeLayout->addStretch(1);
    modeLayout->addWidget(singlePageLabel_);
    modeLayout->addWidget(modeSlider_);
    modeLayout->addWidget(multiPageLabel_);
    modeLayout->addStretch(1);

    // 翻页控件：右下角独立窗口；多页模式下显示。
    pageWindow_ = createWindow(QStringLiteral("pageWindow"));
    pageCard_ = createCard(pageWindow_, QStringLiteral("pageCard"));
    auto* pageLayout = new QHBoxLayout(pageCard_);
    pageLayout->setContentsMargins(12, 7, 12, 7);
    pageLayout->setSpacing(4);
    pageCard_->setMinimumHeight(48);
    previousPageButton_ = makePageButton(
        QStringLiteral("pagePreviousButton"),
        uiText(i18n::Key::PagePrevious),
        true);
    nextPageButton_ = makePageButton(
        QStringLiteral("pageNextButton"),
        uiText(i18n::Key::PageNextNew),
        false);
    pageButton_ = new QToolButton(pageCard_);
    pageButton_->setObjectName(QStringLiteral("pageLabelButton"));
    pageButton_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    pageButton_->setAutoRaise(true);
    pageButton_->setFocusPolicy(Qt::NoFocus);
    pageButton_->setCursor(Qt::PointingHandCursor);
    pageButton_->setToolTip(uiText(i18n::Key::PageSelect));
    pageLayout->addStretch(1);
    pageLayout->addWidget(previousPageButton_);
    pageLayout->addWidget(pageButton_);
    pageLayout->addWidget(nextPageButton_);
    pageLayout->addStretch(1);
}

void FloatingToolbar::applyStyle() {
    setStyleSheet(QStringLiteral(R"(
        #toolbarCard, #modeCard, #pageCard {
            background-color: #F8FAFC;
            border: 1px solid #D7DDE7;
            border-radius: 18px;
        }
        QLabel {
            color: #1F2937;
            font-size: 9.5pt;
        }
        QLabel:disabled {
            color: #9CA3AF;
        }
        QToolButton {
            color: #1F2937;
            background-color: transparent;
            border: none;
            border-radius: 10px;
            padding: 3px 5px;
            font-size: 9pt;
        }
        QToolButton:hover {
            background-color: #EEF2F7;
        }
        QToolButton:pressed {
            background-color: #E2E8F0;
        }
        QToolButton:checked {
            background-color: #E8F0FE;
            color: #2563EB;
        }
        QToolButton:disabled {
            color: #9CA3AF;
        }
        QToolButton#toolClear {
            color: #DC2626;
        }
        QToolButton#toolClear:disabled {
            color: #9CA3AF;
        }
        QToolButton#toolAppIcon {
            padding: 0px;
            border-radius: 10px;
        }
        QToolButton#pagePreviousButton,
        QToolButton#pageNextButton {
            min-width: 28px;
            max-width: 28px;
            min-height: 28px;
            max-height: 28px;
            padding: 0px;
            border-radius: 8px;
            color: #475569;
        }
        QToolButton#pageLabelButton {
            min-height: 28px;
            padding: 2px 8px;
            border-radius: 8px;
            color: #1F2937;
        }
        QToolButton#pageLabelButton:hover {
            background-color: #EEF2F7;
        }
        QPushButton[role="step"] {
            background-color: transparent;
            border: 1px solid #CBD5E1;
            border-radius: 6px;
            color: #1F2937;
            padding: 0px;
            font-weight: 600;
        }
        QPushButton[role="step"]:hover {
            background-color: #EEF2F7;
        }
        QPushButton[role="step"]:disabled {
            color: #CBD5E1;
            border-color: #E2E8F0;
        }
        QPushButton#eraserClearButton {
            background-color: transparent;
            border: none;
            border-radius: 8px;
            padding: 3px 6px;
            color: #DC2626;
            font-size: 9pt;
        }
        QPushButton#eraserClearButton:hover {
            background-color: #FEF2F2;
        }
        QPushButton#eraserClearButton:disabled {
            color: #9CA3AF;
        }
        QCheckBox {
            color: #1F2937;
            font-size: 9.5pt;
            spacing: 6px;
        }
        QCheckBox:disabled {
            color: #9CA3AF;
        }
        QCheckBox::indicator {
            width: 14px;
            height: 14px;
            border: 1px solid #94A3B8;
            border-radius: 3px;
            background-color: #FFFFFF;
        }
        QCheckBox::indicator:hover {
            border-color: #2563EB;
        }
        QCheckBox::indicator:checked {
            border-color: #2563EB;
            background-color: #2563EB;
            image: url(:/assets/check.svg);
        }
        QCheckBox::indicator:disabled {
            background-color: #E5E7EB;
            border-color: #CBD5E1;
        }
        QSlider::groove:horizontal {
            height: 4px;
            background: #DCE3EC;
            border-radius: 2px;
        }
        QSlider::sub-page:horizontal {
            background: #2563EB;
            border-radius: 2px;
        }
        QSlider::handle:horizontal {
            width: 12px;
            height: 12px;
            margin: -6px 0;
            border: 2px solid #2563EB;
            border-radius: 8px;
            background: #FFFFFF;
        }
        QSlider::handle:horizontal:disabled {
            border-color: #CBD5E1;
        }
        QSlider::sub-page:horizontal:disabled {
            background: #CBD5E1;
        }
        QMenu#pageMenu {
            background-color: #FFFFFF;
            border: 1px solid #D7DDE7;
            padding: 6px;
            border-radius: 8px;
        }
        QMenu#pageMenu::item {
            padding: 6px 24px 6px 12px;
            border-radius: 6px;
            color: #1F2937;
        }
        QMenu#pageMenu::item:selected {
            background-color: #EEF2F7;
        }
    )"));
    if (modeWindow_ != nullptr) {
        modeWindow_->setStyleSheet(styleSheet());
    }
    if (pageWindow_ != nullptr) {
        pageWindow_->setStyleSheet(styleSheet());
    }
}

void FloatingToolbar::buildToolsPanel() {
    if (toolsPanel_ == nullptr) {
        return;
    }

    auto* layout = new QHBoxLayout(toolsPanel_);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    layout->addStretch(1);

    auto addPanelButton = [this, layout](
                              ToolIcon icon,
                              i18n::Key key,
                              const QString& objectName,
                              const QColor& color,
                              bool addToEntries) -> QToolButton* {
        auto* button = new QToolButton(toolsPanel_);
        button->setObjectName(objectName);
        button->setText(uiText(key));
        button->setToolTip(uiText(key));
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIcon(makeIcon(icon, color));
        button->setIconSize(QSize(26, 26));
        button->setAutoRaise(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumWidth(44);
        button->setMinimumHeight(46);
        layout->addWidget(button);
        if (addToEntries) {
            toolsPanelEntries_.push_back({button, key});
        }
        return button;
    };
    auto addSeparator = [this, layout]() {
        auto* separator = new QFrame(toolsPanel_);
        separator->setFrameShape(QFrame::NoFrame);
        separator->setFixedSize(1, 28);
        separator->setStyleSheet(QStringLiteral("background-color: #DCE3EC;"));
        separator->setFocusPolicy(Qt::NoFocus);
        layout->addWidget(separator, 0, Qt::AlignVCenter);
    };

    const QColor normal(71, 85, 105);
    addPanelButton(
        ToolIcon::Screenshot,
        i18n::Key::ToolScreenshot,
        QStringLiteral("toolPanelScreenshot"),
        normal,
        true);
    addPanelButton(
        ToolIcon::Save,
        i18n::Key::ToolSave,
        QStringLiteral("toolPanelSave"),
        QColor(37, 99, 235),
        true);
    addPanelButton(
        ToolIcon::Import,
        i18n::Key::ToolImport,
        QStringLiteral("toolPanelImport"),
        QColor(13, 148, 136),
        true);
    addSeparator();
    addPanelButton(
        ToolIcon::VideoPresenter,
        i18n::Key::ToolVideoPresenter,
        QStringLiteral("toolPanelVideoPresenter"),
        QColor(124, 58, 237),
        true);
    fileExplorerButton_ = addPanelButton(
        ToolIcon::FileExplorer,
        i18n::Key::ToolFileExplorer,
        QStringLiteral("toolPanelFileExplorer"),
        QColor(217, 119, 6),
        false);
    connect(fileExplorerButton_, &QToolButton::clicked, this, [this]() {
        if (removableDriveRoot_.empty()) {
            lc::platform::openFileExplorerThisPc();
        } else {
            lc::platform::openFileExplorerAt(removableDriveRoot_);
        }
    });
    addPanelButton(
        ToolIcon::QQ,
        i18n::Key::ToolQQ,
        QStringLiteral("toolPanelQQ"),
        QColor(18, 183, 245),
        true);
    addPanelButton(
        ToolIcon::WeChat,
        i18n::Key::ToolWeChat,
        QStringLiteral("toolPanelWeChat"),
        QColor(7, 193, 96),
        true);
    addPanelButton(
        ToolIcon::DingTalk,
        i18n::Key::ToolDingTalk,
        QStringLiteral("toolPanelDingTalk"),
        QColor(22, 119, 255),
        true);
    addPanelButton(
        ToolIcon::Feishu,
        i18n::Key::ToolFeishu,
        QStringLiteral("toolPanelFeishu"),
        QColor(51, 112, 255),
        true);
    addPanelButton(
        ToolIcon::Browser,
        i18n::Key::ToolBrowser,
        QStringLiteral("toolPanelBrowser"),
        QColor(14, 165, 233),
        true);
    addSeparator();
    addPanelButton(
        ToolIcon::RollCall,
        i18n::Key::ToolRollCall,
        QStringLiteral("toolPanelRollCall"),
        QColor(245, 158, 11),
        true);
    addPanelButton(
        ToolIcon::FaceExtract,
        i18n::Key::ToolFaceExtract,
        QStringLiteral("toolPanelFaceExtract"),
        QColor(139, 92, 246),
        true);
    addSeparator();
    QToolButton* openSettingsButton = addPanelButton(
        ToolIcon::Settings,
        i18n::Key::ToolOpenSettings,
        QStringLiteral("toolPanelOpenSettings"),
        normal,
        true);
    connect(openSettingsButton, &QToolButton::clicked, this, [this]() {
        if (onOpenSettingsRequested) {
            onOpenSettingsRequested();
        }
    });

    layout->addStretch(1);
    updateFileExplorerButton();
}

void FloatingToolbar::setToolsPanelVisible(bool visible) {
    if (toolsPanel_ == nullptr) {
        return;
    }
    if (toolsPanelVisible_ == visible) {
        if (toolsButton_ != nullptr) {
            toolsButton_->setChecked(visible);
        }
        return;
    }
    toolsPanelVisible_ = visible;
    if (toolsButton_ != nullptr) {
        toolsButton_->setChecked(visible);
    }
    if (visible) {
        refreshRemovableDrive();
    }
    updateVisibility();
    updateToolUi();
    refreshGeometry();
    QTimer::singleShot(0, this, [this]() { refreshGeometry(); });
}

void FloatingToolbar::refreshRemovableDrive() {
    const std::string detected = lc::platform::firstRemovableDrive();
    if (detected == removableDriveRoot_) {
        return;
    }
    removableDriveRoot_ = detected;
    updateFileExplorerButton();
}

void FloatingToolbar::updateFileExplorerButton() {
    if (fileExplorerButton_ == nullptr) {
        return;
    }
    const bool hasDrive = !removableDriveRoot_.empty();
    fileExplorerButton_->setText(uiText(i18n::Key::ToolFileExplorer));
    fileExplorerButton_->setIcon(makeIcon(
        hasDrive ? ToolIcon::Usb : ToolIcon::FileExplorer,
        hasDrive ? QColor(22, 163, 74) : QColor(217, 119, 6)));
    if (hasDrive) {
        const QString root = QString::fromStdString(removableDriveRoot_);
        fileExplorerButton_->setToolTip(
            uiText(i18n::Key::FileExplorerUsbTooltip).arg(root));
    } else {
        fileExplorerButton_->setToolTip(
            uiText(i18n::Key::FileExplorerThisPcTooltip));
    }
}

void FloatingToolbar::setWorkspaceMode(WorkspaceMode mode) {
    workspaceMode_ = mode;
    if (toolsPanelVisible_) {
        toolsPanelVisible_ = false;
        if (toolsButton_ != nullptr) {
            toolsButton_->setChecked(false);
        }
    }
    updateVisibility();
    updateToolUi();
    refreshGeometry();
    // 可见性变化后布局请求有时会晚一拍；再排一次几何刷新，避免简化工具栏
    // 短暂保留完整工具栏的宽度。
    QTimer::singleShot(0, this, [this]() { refreshGeometry(); });
}

void FloatingToolbar::setActiveTool(core::Tool tool) {
    activeTool_ = tool;
    updateToolUi();
    refreshGeometry();
}

void FloatingToolbar::setHistoryState(bool canUndo, bool canRedo, bool canClear) {
    undoButton_->setEnabled(canUndo);
    redoButton_->setEnabled(canRedo);
    clearButton_->setEnabled(canClear);
    eraserOptions_->setClearEnabled(canClear);
}

void FloatingToolbar::setPageInfo(int currentPage, int pageCount) {
    pageCount_ = std::max(1, pageCount);
    currentPage_ = std::clamp(currentPage, 0, pageCount_ - 1);

    pageButton_->setText(
        uiText(i18n::Key::PageIndicator)
            .arg(currentPage_ + 1)
            .arg(pageCount_));
    previousPageButton_->setEnabled(currentPage_ > 0);
    refreshGeometry();
}

void FloatingToolbar::setCanvasMode(bool multiPage) {
    multiPage_ = multiPage;
    {
        const QSignalBlocker blocker(modeSlider_);
        modeSlider_->setValue(multiPage_ ? 1 : 0);
    }
    updateModeLabelStyles();
    updateVisibility();
    refreshGeometry();
}

void FloatingToolbar::setPenState(const QColor& color, int opacity, int width) {
    penOptions_->setColor(color);
    penOptions_->setOpacity(opacity);
    penOptions_->setWidth(width);
}

void FloatingToolbar::setEraserWidth(int width) {
    eraserOptions_->setWidth(width);
}

void FloatingToolbar::retranslateUi() {
    setWindowTitle(uiText(i18n::Key::MainWindowTitle));
    appIconButton_->setToolTip(uiText(i18n::Key::DragToolbarTooltip));

    mouseButton_->setText(uiText(i18n::Key::ToolMouse));
    mouseButton_->setToolTip(uiText(i18n::Key::DesktopPointerTooltip));
    lassoButton_->setText(uiText(i18n::Key::ToolLasso));
    lassoButton_->setToolTip(uiText(i18n::Key::PlaceholderTooltip));
    adjustButton_->setText(uiText(i18n::Key::ToolAdjust));
    adjustButton_->setToolTip(uiText(i18n::Key::AdjustHint));
    penButton_->setText(uiText(i18n::Key::ToolPen));
    areaButton_->setText(uiText(i18n::Key::EraserArea));
    lineButton_->setText(uiText(i18n::Key::EraserLine));
    clearButton_->setText(uiText(i18n::Key::Clear));
    undoButton_->setText(uiText(i18n::Key::Undo));
    redoButton_->setText(uiText(i18n::Key::Redo));
    mathButton_->setText(uiText(i18n::Key::ToolMathDraw));
    mathButton_->setToolTip(uiText(i18n::Key::PlaceholderTooltip));
    openFileButton_->setText(uiText(i18n::Key::ToolOpenFile));
    openFileButton_->setToolTip(uiText(i18n::Key::PlaceholderTooltip));
    openWhiteboardButton_->setText(uiText(i18n::Key::ToolOpenWhiteboard));
    openWhiteboardButton_->setToolTip(uiText(i18n::Key::ToolOpenWhiteboard));
    toolsButton_->setText(uiText(i18n::Key::ToolTools));
    toolsButton_->setToolTip(uiText(i18n::Key::ToolsPanelTooltip));
    exitButton_->setText(uiText(i18n::Key::ToolExitWhiteboard));
    exitButton_->setToolTip(uiText(i18n::Key::ExitWhiteboardTooltip));
    hideButton_->setText(uiText(i18n::Key::ToolHide));
    hideButton_->setToolTip(uiText(i18n::Key::PlaceholderTooltip));

    previousPageButton_->setToolTip(uiText(i18n::Key::PagePrevious));
    nextPageButton_->setToolTip(uiText(i18n::Key::PageNextNew));
    pageButton_->setToolTip(uiText(i18n::Key::PageSelect));
    singlePageLabel_->setText(uiText(i18n::Key::ModeSinglePage));
    multiPageLabel_->setText(uiText(i18n::Key::ModeMultiPage));
    adjustHint_->setText(uiText(i18n::Key::AdjustHint));
    for (ToolsPanelEntry& entry : toolsPanelEntries_) {
        entry.button->setText(uiText(entry.labelKey));
        entry.button->setToolTip(uiText(entry.labelKey));
    }
    updateFileExplorerButton();

    penOptions_->retranslateUi();
    eraserOptions_->retranslateUi();
    setPageInfo(currentPage_, pageCount_);
    updateModeLabelStyles();
    refreshGeometry();
}

void FloatingToolbar::updateVisibility() {
    const bool whiteboard = workspaceMode_ == WorkspaceMode::Whiteboard;
    const bool pointerOnly = workspaceMode_ == WorkspaceMode::DesktopPointer;
    const bool fullToolbar = !pointerOnly;
    const bool showUpper = fullToolbar || toolsPanelVisible_;

    mouseButton_->setVisible(!whiteboard);
    lassoButton_->setVisible(fullToolbar);
    adjustButton_->setVisible(fullToolbar);
    penButton_->setVisible(true);
    areaButton_->setVisible(fullToolbar);
    lineButton_->setVisible(fullToolbar);
    clearButton_->setVisible(fullToolbar);
    undoButton_->setVisible(fullToolbar);
    redoButton_->setVisible(fullToolbar);
    mathButton_->setVisible(fullToolbar);
    openFileButton_->setVisible(fullToolbar);
    toolsButton_->setVisible(true);
    exitButton_->setVisible(whiteboard);
    hideButton_->setVisible(true);

    toolsPanel_->setVisible(toolsPanelVisible_);
    upperSection_->setVisible(showUpper);
    sectionDivider_->setVisible(showUpper);
    updateAuxiliaryWindows();
}

void FloatingToolbar::updateToolUi() {
    const bool pointerOnly = workspaceMode_ == WorkspaceMode::DesktopPointer;
    const bool showToolSelection = !pointerOnly;

    penButton_->setChecked(showToolSelection && activeTool_ == core::Tool::Pen);
    adjustButton_->setChecked(showToolSelection && activeTool_ == core::Tool::Adjust);
    areaButton_->setChecked(showToolSelection && activeTool_ == core::Tool::EraserArea);
    lineButton_->setChecked(showToolSelection && activeTool_ == core::Tool::EraserLine);

    toolsPanel_->setVisible(toolsPanelVisible_);
    penOptions_->setVisible(!toolsPanelVisible_ && activeTool_ == core::Tool::Pen);
    eraserOptions_->setVisible(!toolsPanelVisible_ && core::isEraserTool(activeTool_));
    adjustHint_->setVisible(!toolsPanelVisible_ && activeTool_ == core::Tool::Adjust);
    if (core::isEraserTool(activeTool_)) {
        eraserOptions_->setMode(activeTool_);
    }
    eraserOptions_->setWidthEnabled(activeTool_ != core::Tool::EraserLine);

    updateToolButtonIcons();
}

void FloatingToolbar::updateModeLabelStyles() {
    const bool singleActive = !multiPage_;
    singlePageLabel_->setStyleSheet(singleActive
        ? QStringLiteral("color: #2563EB; font-weight: 600;")
        : QStringLiteral("color: #64748B;"));
    multiPageLabel_->setStyleSheet(singleActive
        ? QStringLiteral("color: #64748B;")
        : QStringLiteral("color: #2563EB; font-weight: 600;"));
}

void FloatingToolbar::updateToolButtonIcons() {
    const bool pointerOnly = workspaceMode_ == WorkspaceMode::DesktopPointer;
    const bool penActive = !pointerOnly && activeTool_ == core::Tool::Pen;
    const bool adjustActive = !pointerOnly && activeTool_ == core::Tool::Adjust;
    const bool areaActive = !pointerOnly && activeTool_ == core::Tool::EraserArea;
    const bool lineActive = !pointerOnly && activeTool_ == core::Tool::EraserLine;

    penButton_->setIcon(makeIcon(ToolIcon::Pen, penActive ? kActiveIconColor : kNormalIconColor));
    adjustButton_->setIcon(makeIcon(
        ToolIcon::Adjust,
        adjustActive ? kActiveIconColor : kNormalIconColor));
    areaButton_->setIcon(makeIcon(
        ToolIcon::EraserArea,
        areaActive ? kActiveIconColor : kNormalIconColor));
    lineButton_->setIcon(makeIcon(
        ToolIcon::EraserLine,
        lineActive ? kActiveIconColor : kNormalIconColor));
}

void FloatingToolbar::refreshGeometry() {
    if (QLayout* toolbarLayout = layout()) {
        toolbarLayout->invalidate();
        toolbarLayout->activate();
    }

    const QRect before = geometry();
    adjustSize();
    if (isVisible()) {
        if (hasPositionAnchor_) {
            QScreen* screen = QGuiApplication::primaryScreen();
            const QRect available = screen != nullptr
                ? screen->availableGeometry()
                : QRect(pos(), size());
            int newX = positionAnchorCenterX_ - width() / 2;
            int newY = positionAnchorBottom_ - height() + 1;
            newX = std::clamp(
                newX,
                available.left(),
                std::max(available.left(), available.right() - width() + 1));
            newY = std::clamp(
                newY,
                available.top(),
                std::max(available.top(), available.bottom() - height() + 1));
            move(newX, newY);
            positionAnchorCenterX_ = newX + width() / 2;
            positionAnchorBottom_ = newY + height() - 1;
        } else if (before.width() > 0 && before.height() > 0) {
            const int newX = before.x() + (before.width() - width()) / 2;
            const int newY = before.bottom() - height() + 1;
            move(newX, newY);
        }
    }
    positionAuxiliaryWindows();
}

void FloatingToolbar::raiseFloatingWindows() {
    if (modeWindow_ != nullptr && modeWindow_->isVisible()) {
        modeWindow_->raise();
    }
    if (pageWindow_ != nullptr && pageWindow_->isVisible()) {
        pageWindow_->raise();
    }
    raise();
}

void FloatingToolbar::updateAuxiliaryWindows() {
    if (modeWindow_ == nullptr || pageWindow_ == nullptr) {
        return;
    }
    const bool whiteboard = workspaceMode_ == WorkspaceMode::Whiteboard;
    const bool toolbarVisible = isVisible();
    const bool showMode = toolbarVisible && whiteboard;
    const bool showPage = showMode && multiPage_;
    const bool modeWasVisible = modeWindow_->isVisible();
    const bool pageWasVisible = pageWindow_->isVisible();

    modeWindow_->setVisible(showMode);
    pageWindow_->setVisible(showPage);
    if (showMode || showPage) {
        positionAuxiliaryWindows();
    }
    if (showMode && !modeWasVisible) {
        modeWindow_->raise();
    }
    if (showPage && !pageWasVisible) {
        pageWindow_->raise();
    }
}

void FloatingToolbar::positionAuxiliaryWindows() {
    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen == nullptr) {
        return;
    }
    const QRect available = screen->availableGeometry();
    const int margin = 10;
    const int bottom = available.bottom() - margin + 1;

    auto place = [&](QWidget* window, bool alignLeft) {
        if (window == nullptr || !window->isVisible()) {
            return;
        }
        window->adjustSize();
        const int x = alignLeft
            ? available.left() + margin
            : available.right() + 1 - margin - window->width();
        const int y = bottom - window->height();
        const int clampedX = std::clamp(
            x,
            available.left(),
            std::max(available.left(), available.right() - window->width() + 1));
        const int clampedY = std::clamp(
            y,
            available.top(),
            std::max(available.top(), available.bottom() - window->height() + 1));
        window->move(clampedX, clampedY);
    };
    place(modeWindow_, true);
    place(pageWindow_, false);
}

void FloatingToolbar::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    updateVisibility();
}

void FloatingToolbar::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    updateAuxiliaryWindows();
}

void FloatingToolbar::placeDefault(bool whiteboardMode) {
    if (layout()) {
        layout()->activate();
    }
    adjustSize();

    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen == nullptr) {
        return;
    }

    const QRect screenRect = screen->geometry();
    const QRect available = screen->availableGeometry();
    // 白板窗口本身给任务栏留出了高度；桌面模式再按需求往上让一个任务栏高度。
    const int taskbarInset = std::max(0, screenRect.bottom() - available.bottom());
    const int margin = 10;

    const int bottom = available.bottom() - margin
        - (whiteboardMode ? 0 : taskbarInset);
    int x = available.center().x() - width() / 2;
    int y = bottom - height() + 1;
    x = std::clamp(x, available.left(), std::max(available.left(), available.right() - width() + 1));
    y = std::clamp(y, available.top(), std::max(available.top(), available.bottom() - height() + 1));
    move(x, y);
    hasPositionAnchor_ = true;
    positionAnchorCenterX_ = x + width() / 2;
    positionAnchorBottom_ = y + height() - 1;
}

void FloatingToolbar::showPageMenu() {
    QMenu menu(this);
    menu.setObjectName(QStringLiteral("pageMenu"));
    menu.setWindowFlag(Qt::WindowStaysOnTopHint, true);

    for (int i = 0; i < pageCount_; ++i) {
        QAction* action = menu.addAction(
            uiText(i18n::Key::PageNumber).arg(i + 1));
        action->setCheckable(true);
        action->setChecked(i == currentPage_);
        connect(action, &QAction::triggered, this, [this, i]() {
            if (onPageSelected) {
                onPageSelected(i);
            }
        });
    }

    const QPoint global = pageButton_->mapToGlobal(
        QPoint(0, pageButton_->height()));
    menu.exec(global);
}

bool FloatingToolbar::eventFilter(QObject* watched, QEvent* event) {
    if (watched == appIconButton_) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() == Qt::LeftButton) {
                dragging_ = true;
                dragStartGlobal_ = mouse->globalPosition().toPoint();
                dragStartWindow_ = pos();
                appIconButton_->setCursor(Qt::ClosedHandCursor);
                return true;
            }
        } else if (event->type() == QEvent::MouseMove && dragging_) {
            auto* mouse = static_cast<QMouseEvent*>(event);
            const QPoint delta = mouse->globalPosition().toPoint() - dragStartGlobal_;
            move(dragStartWindow_ + delta);
            return true;
        } else if (event->type() == QEvent::MouseButtonRelease && dragging_) {
            finishDrag();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void FloatingToolbar::finishDrag() {
    dragging_ = false;
    appIconButton_->setCursor(Qt::OpenHandCursor);
    hasPositionAnchor_ = true;
    positionAnchorCenterX_ = x() + width() / 2;
    positionAnchorBottom_ = y() + height() - 1;
}

} // namespace lc::qt

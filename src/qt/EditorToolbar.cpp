#include "qt/EditorToolbar.h"

#include "qt/CanvasWidget.h"
#include "qt/EraserOptionsWidget.h"
#include "qt/QtI18n.h"

#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QStyle>

#include <cmath>

namespace lc::qt {
namespace {

QFrame* makeSeparator(QWidget* parent) {
    auto* separator = new QFrame(parent);
    separator->setFrameShape(QFrame::VLine);
    separator->setFrameShadow(QFrame::Sunken);
    separator->setFocusPolicy(Qt::NoFocus);
    return separator;
}

} // namespace

EditorToolbar::EditorToolbar(CanvasWidget* canvas, QWidget* parent)
    : QWidget(parent)
    , canvas_(canvas) {
    setObjectName(QStringLiteral("editorToolbar"));

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 5, 8, 5);
    layout->setSpacing(6);

    penButton_ = new QPushButton(uiText(i18n::Key::ToolPen), this);
    penButton_->setCheckable(true);
    penButton_->setFocusPolicy(Qt::NoFocus);
    penButton_->setObjectName(QStringLiteral("toolPenButton"));

    eraserButton_ = new QPushButton(uiText(i18n::Key::ToolEraser), this);
    eraserButton_->setCheckable(true);
    eraserButton_->setFocusPolicy(Qt::NoFocus);
    eraserButton_->setObjectName(QStringLiteral("toolEraserButton"));

    auto* toolGroup = new QButtonGroup(this);
    toolGroup->setExclusive(true);
    toolGroup->addButton(penButton_, 0);
    toolGroup->addButton(eraserButton_, 1);

    eraserOptions_ = new EraserOptionsWidget(this);
    eraserOptions_->onWidthChanged = [this](int width) {
        canvas_->setEraserWidthScreen(width);
    };
    eraserOptions_->onModeSelected = [this](core::Tool mode) {
        lastEraserTool_ = mode;
        canvas_->setTool(mode);
    };
    eraserOptions_->onClearRequested = [this]() {
        (void)canvas_->clearDocument();
    };
    eraserOptions_->setWidth(static_cast<int>(std::lround(canvas_->eraserWidthScreen())));
    canvas_->setEraserWidthScreen(eraserOptions_->width());

    undoButton_ = new QPushButton(
        style()->standardIcon(QStyle::SP_ArrowBack),
        uiText(i18n::Key::Undo),
        this);
    undoButton_->setFocusPolicy(Qt::NoFocus);
    undoButton_->setObjectName(QStringLiteral("undoButton"));

    redoButton_ = new QPushButton(
        style()->standardIcon(QStyle::SP_ArrowForward),
        uiText(i18n::Key::Redo),
        this);
    redoButton_->setFocusPolicy(Qt::NoFocus);
    redoButton_->setObjectName(QStringLiteral("redoButton"));

    clearButton_ = new QPushButton(
        style()->standardIcon(QStyle::SP_TrashIcon),
        uiText(i18n::Key::Clear),
        this);
    clearButton_->setFocusPolicy(Qt::NoFocus);
    clearButton_->setObjectName(QStringLiteral("topClearButton"));

    layout->addWidget(penButton_);
    layout->addWidget(eraserButton_);
    layout->addWidget(makeSeparator(this));
    layout->addWidget(eraserOptions_);
    layout->addStretch(1);
    layout->addWidget(undoButton_);
    layout->addWidget(redoButton_);
    layout->addWidget(clearButton_);

    connect(toolGroup, &QButtonGroup::idClicked, this, [this](int id) {
        if (id == 0) {
            canvas_->setTool(core::Tool::Pen);
        } else {
            canvas_->setTool(lastEraserTool_);
        }
    });
    connect(undoButton_, &QPushButton::clicked, this, [this]() {
        (void)canvas_->undo();
    });
    connect(redoButton_, &QPushButton::clicked, this, [this]() {
        (void)canvas_->redo();
    });
    connect(clearButton_, &QPushButton::clicked, this, [this]() {
        (void)canvas_->clearDocument();
    });

    refresh();
}

void EditorToolbar::refresh() {
    const core::Tool tool = canvas_->tool();
    const bool eraserActive = core::isEraserTool(tool);
    if (eraserActive) {
        lastEraserTool_ = tool;
    }

    penButton_->setChecked(tool == core::Tool::Pen);
    eraserButton_->setChecked(eraserActive);
    eraserOptions_->setVisible(eraserActive);
    if (eraserActive) {
        eraserOptions_->setMode(tool);
    }
    eraserOptions_->setWidthEnabled(tool != core::Tool::EraserLine);

    undoButton_->setEnabled(canvas_->canUndo());
    redoButton_->setEnabled(canvas_->canRedo());

    const bool hasContent = canvas_->hasCommittedStrokes();
    clearButton_->setEnabled(hasContent);
    eraserOptions_->setClearEnabled(hasContent);
}

} // namespace lc::qt

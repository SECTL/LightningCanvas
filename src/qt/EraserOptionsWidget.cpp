#include "qt/EraserOptionsWidget.h"

#include "qt/IconFactory.h"
#include "qt/OptionSliderWidget.h"
#include "qt/QtI18n.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>

namespace lc::qt {
namespace {

QFrame* makeSeparator(QWidget* parent) {
    auto* separator = new QFrame(parent);
    separator->setFrameShape(QFrame::NoFrame);
    separator->setFixedWidth(1);
    separator->setStyleSheet(QStringLiteral("background-color: #DCE3EC;"));
    separator->setFocusPolicy(Qt::NoFocus);
    return separator;
}

void prepareControl(QWidget* widget) {
    // 让点击工具栏控件时键盘焦点仍留在画布上（Ctrl+Z / Ctrl+Y 直接可用）。
    widget->setFocusPolicy(Qt::NoFocus);
}

} // namespace

EraserOptionsWidget::EraserOptionsWidget(QWidget* parent)
    : QWidget(parent) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 4, 8, 4);
    layout->setSpacing(6);

    widthSlider_ = new OptionSliderWidget(
        uiText(i18n::Key::EraserWidth),
        kMinWidth,
        kMaxWidth,
        kDefaultWidth,
        kButtonStep,
        this);
    widthSlider_->setObjectName(QStringLiteral("eraserWidthRow"));
    widthSlider_->slider()->setObjectName(QStringLiteral("eraserWidthSlider"));
    widthSlider_->valueLabel()->setObjectName(QStringLiteral("eraserWidthValue"));

    modeLabel_ = new QLabel(uiText(i18n::Key::EraserMode), this);
    areaCheck_ = new QCheckBox(uiText(i18n::Key::EraserArea), this);
    lineCheck_ = new QCheckBox(uiText(i18n::Key::EraserLine), this);
    areaCheck_->setObjectName(QStringLiteral("eraserAreaMode"));
    lineCheck_->setObjectName(QStringLiteral("eraserLineMode"));
    prepareControl(areaCheck_);
    prepareControl(lineCheck_);

    modeGroup_ = new QButtonGroup(this);
    modeGroup_->setExclusive(true);
    modeGroup_->addButton(areaCheck_, 0);
    modeGroup_->addButton(lineCheck_, 1);
    areaCheck_->setChecked(true);

    clearButton_ = new QPushButton(
        makeIcon(ToolIcon::Clear, QColor(220, 38, 38)),
        uiText(i18n::Key::Clear),
        this);
    clearButton_->setObjectName(QStringLiteral("eraserClearButton"));
    clearButton_->setFlat(true);
    clearButton_->setIconSize(QSize(16, 16));
    clearButton_->setCursor(Qt::PointingHandCursor);
    prepareControl(clearButton_);

    layout->addWidget(widthSlider_);
    layout->addWidget(makeSeparator(this));
    layout->addWidget(modeLabel_);
    layout->addWidget(areaCheck_);
    layout->addWidget(lineCheck_);
    layout->addWidget(makeSeparator(this));
    layout->addWidget(clearButton_);

    widthSlider_->onValueChanged = [this](int value) {
        if (onWidthChanged) {
            onWidthChanged(value);
        }
    };
    connect(modeGroup_, &QButtonGroup::idClicked, this, [this](int id) {
        if (onModeSelected) {
            onModeSelected(id == 0 ? core::Tool::EraserArea : core::Tool::EraserLine);
        }
    });
    connect(clearButton_, &QPushButton::clicked, this, [this]() {
        if (onClearRequested) {
            onClearRequested();
        }
    });
}

int EraserOptionsWidget::width() const {
    return widthSlider_->value();
}

void EraserOptionsWidget::setWidth(int width) {
    widthSlider_->setValue(width);
}

core::Tool EraserOptionsWidget::mode() const {
    return lineCheck_->isChecked() ? core::Tool::EraserLine : core::Tool::EraserArea;
}

void EraserOptionsWidget::setMode(core::Tool mode) {
    // QButtonGroup 的互斥状态下不允许两个都取消；切换时临时关闭互斥。
    modeGroup_->setExclusive(false);
    areaCheck_->setChecked(mode == core::Tool::EraserArea);
    lineCheck_->setChecked(mode == core::Tool::EraserLine);
    modeGroup_->setExclusive(true);
}

void EraserOptionsWidget::setClearEnabled(bool enabled) {
    clearButton_->setEnabled(enabled);
}

void EraserOptionsWidget::setWidthEnabled(bool enabled) {
    widthSlider_->setControlsEnabled(enabled);
}

void EraserOptionsWidget::retranslateUi() {
    widthSlider_->setLabelText(uiText(i18n::Key::EraserWidth));
    modeLabel_->setText(uiText(i18n::Key::EraserMode));
    areaCheck_->setText(uiText(i18n::Key::EraserArea));
    lineCheck_->setText(uiText(i18n::Key::EraserLine));
    clearButton_->setText(uiText(i18n::Key::Clear));
}

} // namespace lc::qt

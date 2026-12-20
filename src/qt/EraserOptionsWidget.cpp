#include "qt/EraserOptionsWidget.h"

#include "qt/QtI18n.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>

#include <algorithm>

namespace lc::qt {
namespace {

QFrame* makeSeparator(QWidget* parent) {
    auto* separator = new QFrame(parent);
    separator->setFrameShape(QFrame::VLine);
    separator->setFrameShadow(QFrame::Sunken);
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

    widthLabel_ = new QLabel(uiText(i18n::Key::EraserWidth), this);
    minusButton_ = new QPushButton(QStringLiteral("-"), this);
    minusButton_->setFixedWidth(28);
    minusButton_->setAutoRepeat(true);
    minusButton_->setObjectName(QStringLiteral("eraserWidthMinus"));
    prepareControl(minusButton_);

    widthSlider_ = new QSlider(Qt::Horizontal, this);
    widthSlider_->setRange(kMinWidth, kMaxWidth);
    widthSlider_->setValue(kDefaultWidth);
    widthSlider_->setSingleStep(1);
    widthSlider_->setPageStep(8);
    widthSlider_->setMinimumWidth(180);
    widthSlider_->setMaximumWidth(280);
    widthSlider_->setObjectName(QStringLiteral("eraserWidthSlider"));
    prepareControl(widthSlider_);

    widthValue_ = new QLabel(QString::number(kDefaultWidth), this);
    widthValue_->setMinimumWidth(28);
    widthValue_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    plusButton_ = new QPushButton(QStringLiteral("+"), this);
    plusButton_->setFixedWidth(28);
    plusButton_->setAutoRepeat(true);
    plusButton_->setObjectName(QStringLiteral("eraserWidthPlus"));
    prepareControl(plusButton_);

    auto* modeLabel = new QLabel(uiText(i18n::Key::EraserMode), this);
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
        style()->standardIcon(QStyle::SP_TrashIcon),
        uiText(i18n::Key::Clear),
        this);
    clearButton_->setObjectName(QStringLiteral("eraserClearButton"));
    prepareControl(clearButton_);

    layout->addWidget(widthLabel_);
    layout->addWidget(minusButton_);
    layout->addWidget(widthSlider_);
    layout->addWidget(widthValue_);
    layout->addWidget(plusButton_);
    layout->addWidget(makeSeparator(this));
    layout->addWidget(modeLabel);
    layout->addWidget(areaCheck_);
    layout->addWidget(lineCheck_);
    layout->addWidget(makeSeparator(this));
    layout->addWidget(clearButton_);

    connect(minusButton_, &QPushButton::clicked, this, [this]() {
        widthSlider_->setValue(widthSlider_->value() - kButtonStep);
    });
    connect(plusButton_, &QPushButton::clicked, this, [this]() {
        widthSlider_->setValue(widthSlider_->value() + kButtonStep);
    });
    connect(widthSlider_, &QSlider::valueChanged, this, [this](int value) {
        widthValue_->setText(QString::number(value));
        if (onWidthChanged) {
            onWidthChanged(value);
        }
    });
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
    const QSignalBlocker blocker(widthSlider_);
    widthSlider_->setValue(std::clamp(width, kMinWidth, kMaxWidth));
    widthValue_->setText(QString::number(widthSlider_->value()));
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
    widthLabel_->setEnabled(enabled);
    minusButton_->setEnabled(enabled);
    widthSlider_->setEnabled(enabled);
    widthValue_->setEnabled(enabled);
    plusButton_->setEnabled(enabled);
}

} // namespace lc::qt

#include "qt/OptionSliderWidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>

#include <algorithm>

namespace lc::qt {

OptionSliderWidget::OptionSliderWidget(
    const QString& label,
    int minimum,
    int maximum,
    int value,
    int step,
    QWidget* parent)
    : QWidget(parent)
    , step_(std::max(1, step)) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    label_ = new QLabel(label, this);
    label_->setMinimumWidth(34);

    minusButton_ = new QPushButton(QStringLiteral("-"), this);
    minusButton_->setFixedSize(24, 24);
    minusButton_->setAutoRepeat(true);
    minusButton_->setFocusPolicy(Qt::NoFocus);
    minusButton_->setProperty("role", QStringLiteral("step"));
    minusButton_->setObjectName(QStringLiteral("optionMinus"));

    slider_ = new QSlider(Qt::Horizontal, this);
    slider_->setRange(minimum, maximum);
    slider_->setValue(std::clamp(value, minimum, maximum));
    slider_->setSingleStep(1);
    slider_->setPageStep(std::max(1, step));
    slider_->setMinimumWidth(110);
    slider_->setMaximumWidth(190);
    slider_->setFocusPolicy(Qt::NoFocus);

    valueLabel_ = new QLabel(QString::number(slider_->value()), this);
    valueLabel_->setMinimumWidth(28);
    valueLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    plusButton_ = new QPushButton(QStringLiteral("+"), this);
    plusButton_->setFixedSize(24, 24);
    plusButton_->setAutoRepeat(true);
    plusButton_->setFocusPolicy(Qt::NoFocus);
    plusButton_->setProperty("role", QStringLiteral("step"));
    plusButton_->setObjectName(QStringLiteral("optionPlus"));

    layout->addWidget(label_);
    layout->addWidget(minusButton_);
    layout->addWidget(slider_);
    layout->addWidget(valueLabel_);
    layout->addWidget(plusButton_);

    connect(minusButton_, &QPushButton::clicked, this, [this]() {
        slider_->setValue(slider_->value() - step_);
    });
    connect(plusButton_, &QPushButton::clicked, this, [this]() {
        slider_->setValue(slider_->value() + step_);
    });
    connect(slider_, &QSlider::valueChanged, this, [this](int newValue) {
        valueLabel_->setText(QString::number(newValue));
        if (onValueChanged) {
            onValueChanged(newValue);
        }
    });
}

int OptionSliderWidget::value() const {
    return slider_->value();
}

void OptionSliderWidget::setValue(int value) {
    const QSignalBlocker blocker(slider_);
    slider_->setValue(value);
    valueLabel_->setText(QString::number(slider_->value()));
}

void OptionSliderWidget::setControlsEnabled(bool enabled) {
    label_->setEnabled(enabled);
    minusButton_->setEnabled(enabled);
    slider_->setEnabled(enabled);
    valueLabel_->setEnabled(enabled);
    plusButton_->setEnabled(enabled);
}

void OptionSliderWidget::setLabelText(const QString& text) {
    label_->setText(text);
}

} // namespace lc::qt

#include "qt/PenOptionsWidget.h"

#include "qt/IconFactory.h"
#include "qt/OptionSliderWidget.h"
#include "qt/QtI18n.h"

#include <QColorDialog>
#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSlider>

#include <algorithm>
#include <array>

namespace lc::qt {
namespace {

const std::array<QColor, 7> kPresetColors = {
    QColor(0, 0, 0),
    QColor(255, 0, 0),
    QColor(255, 165, 0),
    QColor(255, 255, 0),
    QColor(22, 163, 74),
    QColor(37, 99, 235),
    QColor(147, 51, 234),
};

QString colorStyle(const QColor& color) {
    return QStringLiteral(
        "QPushButton { background-color: %1; border: 2px solid #CBD5E1; border-radius: 6px; }"
        "QPushButton:hover { border-color: #94A3B8; }"
        "QPushButton:checked { border: 2px solid #2563EB; }")
        .arg(color.name());
}

QFrame* makeSeparator(QWidget* parent) {
    auto* separator = new QFrame(parent);
    separator->setFixedWidth(1);
    separator->setStyleSheet(QStringLiteral("background-color: #DCE3EC;"));
    return separator;
}

} // namespace

PenOptionsWidget::PenOptionsWidget(QWidget* parent)
    : QWidget(parent)
    , color_(kPresetColors.front()) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* colorsLayout = new QHBoxLayout();
    colorsLayout->setContentsMargins(0, 0, 0, 0);
    colorsLayout->setSpacing(5);

    swatches_.reserve(kPresetColors.size());
    for (std::size_t i = 0; i < kPresetColors.size(); ++i) {
        const QColor preset = kPresetColors[i];
        auto* swatch = new QPushButton(this);
        swatch->setFixedSize(24, 24);
        swatch->setCheckable(true);
        swatch->setFocusPolicy(Qt::NoFocus);
        swatch->setCursor(Qt::PointingHandCursor);
        swatch->setObjectName(QStringLiteral("penSwatch%1").arg(i));
        swatch->setStyleSheet(colorStyle(preset));
        swatch->setToolTip(preset.name());
        swatches_.push_back(swatch);
        colorsLayout->addWidget(swatch);
        connect(swatch, &QPushButton::clicked, this, [this, preset]() {
            applyColor(preset, true);
        });
    }

    paletteButton_ = new QPushButton(this);
    paletteButton_->setFixedSize(24, 24);
    paletteButton_->setCheckable(true);
    paletteButton_->setFocusPolicy(Qt::NoFocus);
    paletteButton_->setCursor(Qt::PointingHandCursor);
    paletteButton_->setObjectName(QStringLiteral("penPaletteButton"));
    paletteButton_->setToolTip(uiText(i18n::Key::Palette));
    paletteButton_->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: transparent; border: 2px solid #CBD5E1;"
        " border-radius: 6px; padding: 1px; }"
        "QPushButton:hover { border-color: #94A3B8; }"
        "QPushButton:checked { border-color: #2563EB; }"));
    colorsLayout->addWidget(paletteButton_);
    connect(paletteButton_, &QPushButton::clicked, this, [this]() {
        chooseCustomColor();
    });

    opacitySlider_ = new OptionSliderWidget(
        uiText(i18n::Key::PenOpacity),
        kMinOpacity,
        kMaxOpacity,
        kDefaultOpacity,
        5,
        this);
    opacitySlider_->setObjectName(QStringLiteral("penOpacityRow"));
    opacitySlider_->slider()->setObjectName(QStringLiteral("penOpacitySlider"));
    opacitySlider_->setToolTip(uiText(i18n::Key::PenOpacityTooltip));
    opacitySlider_->onValueChanged = [this](int value) {
        if (onOpacityChanged) {
            onOpacityChanged(value);
        }
    };

    widthSlider_ = new OptionSliderWidget(
        uiText(i18n::Key::EraserWidth),
        kMinWidth,
        kMaxWidth,
        kDefaultWidth,
        1,
        this);
    widthSlider_->setObjectName(QStringLiteral("penWidthRow"));
    widthSlider_->slider()->setObjectName(QStringLiteral("penWidthSlider"));
    widthSlider_->slider()->setMaximumWidth(140);
    opacitySlider_->slider()->setMaximumWidth(140);
    widthSlider_->onValueChanged = [this](int value) {
        if (onWidthChanged) {
            onWidthChanged(value);
        }
    };

    layout->addLayout(colorsLayout);
    layout->addWidget(makeSeparator(this));
    layout->addWidget(opacitySlider_);
    layout->addWidget(makeSeparator(this));
    layout->addWidget(widthSlider_);

    applyColor(color_, false);
}

int PenOptionsWidget::opacity() const {
    return opacitySlider_->value();
}

int PenOptionsWidget::width() const {
    return widthSlider_->value();
}

void PenOptionsWidget::setColor(const QColor& color) {
    applyColor(QColor(color.red(), color.green(), color.blue()), false);
}

void PenOptionsWidget::setOpacity(int opacity) {
    opacitySlider_->setValue(opacity);
}

void PenOptionsWidget::setWidth(int width) {
    widthSlider_->setValue(width);
}

void PenOptionsWidget::applyColor(const QColor& color, bool notify) {
    color_ = QColor(color.red(), color.green(), color.blue());
    for (std::size_t i = 0; i < swatches_.size(); ++i) {
        swatches_[i]->setChecked(color_.rgb() == kPresetColors[i].rgb());
    }
    const bool isPreset = std::any_of(
        kPresetColors.begin(),
        kPresetColors.end(),
        [this](const QColor& preset) { return color_.rgb() == preset.rgb(); });
    paletteButton_->setChecked(!isPreset);
    updatePaletteAppearance(isPreset);
    if (notify && onColorChanged) {
        onColorChanged(color_);
    }
}

void PenOptionsWidget::chooseCustomColor() {
    QColorDialog dialog(color_, this);
    dialog.setWindowTitle(uiText(i18n::Key::Palette));
    dialog.setCurrentColor(color_);
    dialog.setOption(QColorDialog::DontUseNativeDialog, true);
    dialog.setWindowFlag(Qt::WindowStaysOnTopHint, true);
    if (dialog.exec() != QDialog::Accepted) {
        applyColor(color_, false);
        return;
    }
    applyColor(dialog.selectedColor(), true);
}

void PenOptionsWidget::updatePaletteAppearance(bool isPreset) {
    paletteButton_->setIcon(makePaletteIcon(
        isPreset ? QColor(203, 213, 225) : color_));
    paletteButton_->setIconSize(QSize(18, 18));
}

void PenOptionsWidget::retranslateUi() {
    paletteButton_->setToolTip(uiText(i18n::Key::Palette));
    opacitySlider_->setLabelText(uiText(i18n::Key::PenOpacity));
    opacitySlider_->setToolTip(uiText(i18n::Key::PenOpacityTooltip));
    widthSlider_->setLabelText(uiText(i18n::Key::EraserWidth));
}

} // namespace lc::qt

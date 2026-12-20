#pragma once

#include <QWidget>

#include <functional>

class QLabel;
class QPushButton;
class QSlider;

namespace lc::qt {

// 通用滑条行：标签 + 减号 + 滑条 + 数值 + 加号。
// 笔的透明度 / 粗细、橡皮的粗细都复用这个控件，避免重复实现。
class OptionSliderWidget final : public QWidget {
public:
    OptionSliderWidget(
        const QString& label,
        int minimum,
        int maximum,
        int value,
        int step,
        QWidget* parent = nullptr);

    int value() const;
    void setValue(int value);
    void setControlsEnabled(bool enabled);
    void setLabelText(const QString& text);

    QSlider* slider() const { return slider_; }
    QLabel* valueLabel() const { return valueLabel_; }

    std::function<void(int)> onValueChanged;

private:
    QLabel* label_ = nullptr;
    QPushButton* minusButton_ = nullptr;
    QSlider* slider_ = nullptr;
    QLabel* valueLabel_ = nullptr;
    QPushButton* plusButton_ = nullptr;
    int step_ = 1;
};

} // namespace lc::qt

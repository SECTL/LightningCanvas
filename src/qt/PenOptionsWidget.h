#pragma once

#include <QColor>
#include <QWidget>

#include <functional>
#include <vector>

class QPushButton;

namespace lc::qt {

class OptionSliderWidget;

// 笔选项：7 个预设颜色 + 调色盘、透明度滑条、粗细滑条。
// 与橡皮选项一样，只负责界面，真正的 Brush 由上层控制器维护。
class PenOptionsWidget final : public QWidget {
public:
    static constexpr int kMinWidth = 1;
    static constexpr int kMaxWidth = 32;
    static constexpr int kDefaultWidth = 3;
    static constexpr int kMinOpacity = 10;
    static constexpr int kMaxOpacity = 100;
    static constexpr int kDefaultOpacity = 100;

    explicit PenOptionsWidget(QWidget* parent = nullptr);

    QColor color() const { return color_; }
    int opacity() const;
    int width() const;

    void setColor(const QColor& color);
    void setOpacity(int opacity);
    void setWidth(int width);
    void retranslateUi();

    std::function<void(const QColor&)> onColorChanged;
    std::function<void(int)> onOpacityChanged;
    std::function<void(int)> onWidthChanged;

private:
    void applyColor(const QColor& color, bool notify);
    void chooseCustomColor();
    void updatePaletteAppearance(bool isPreset);

    QColor color_;
    std::vector<QPushButton*> swatches_;
    QPushButton* paletteButton_ = nullptr;
    OptionSliderWidget* opacitySlider_ = nullptr;
    OptionSliderWidget* widthSlider_ = nullptr;
};

} // namespace lc::qt

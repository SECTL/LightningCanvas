#pragma once

#include "core/Tool.h"

#include <QWidget>

#include <functional>

class QCheckBox;
class QButtonGroup;
class QLabel;
class QPushButton;
class QSlider;

namespace lc::qt {

// 橡皮选项：粗细滑条 + 加减按钮、面积擦 / 线擦两个复选框、清空按钮。
// 不依赖上层工具栏，阶段 3 可以直接把它放进完整工具栏的上半部分。
class EraserOptionsWidget final : public QWidget {
public:
    static constexpr int kMinWidth = 4;
    static constexpr int kMaxWidth = 160;
    static constexpr int kDefaultWidth = 24;
    static constexpr int kButtonStep = 4;

    explicit EraserOptionsWidget(QWidget* parent = nullptr);

    int width() const;
    void setWidth(int width);

    core::Tool mode() const;
    void setMode(core::Tool mode);

    void setClearEnabled(bool enabled);
    // 线擦只认指针尖端的命中，不使用擦除粗细；切入线擦时把粗细控件置灰。
    void setWidthEnabled(bool enabled);

    std::function<void(int)> onWidthChanged;
    std::function<void(core::Tool)> onModeSelected;
    std::function<void()> onClearRequested;

private:
    QLabel* widthLabel_ = nullptr;
    QSlider* widthSlider_ = nullptr;
    QLabel* widthValue_ = nullptr;
    QPushButton* minusButton_ = nullptr;
    QPushButton* plusButton_ = nullptr;
    QCheckBox* areaCheck_ = nullptr;
    QCheckBox* lineCheck_ = nullptr;
    QButtonGroup* modeGroup_ = nullptr;
    QPushButton* clearButton_ = nullptr;
};

} // namespace lc::qt

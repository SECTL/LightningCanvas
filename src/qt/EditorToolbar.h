#pragma once

#include "core/Tool.h"

#include <QWidget>

class QPushButton;

namespace lc::qt {

class CanvasWidget;
class EraserOptionsWidget;

// 阶段 2 的临时测试工具条：切换笔 / 橡皮、显示橡皮选项、撤销 / 重做 / 清空。
// 阶段 3 会用完整的底部浮动工具栏替换它；EraserOptionsWidget 会继续复用。
class EditorToolbar final : public QWidget {
public:
    explicit EditorToolbar(CanvasWidget* canvas, QWidget* parent = nullptr);

    void refresh();

private:
    CanvasWidget* canvas_ = nullptr;
    QPushButton* penButton_ = nullptr;
    QPushButton* eraserButton_ = nullptr;
    EraserOptionsWidget* eraserOptions_ = nullptr;
    QPushButton* undoButton_ = nullptr;
    QPushButton* redoButton_ = nullptr;
    QPushButton* clearButton_ = nullptr;
    core::Tool lastEraserTool_ = core::Tool::EraserArea;
};

} // namespace lc::qt

#pragma once

#include "core/CanvasController.h"
#include "core/VelocityTracker.h"

#include <QElapsedTimer>
#include <QPointF>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <memory>

class QEvent;
class QKeyEvent;
class QMouseEvent;
class QPainter;
class QPaintEvent;
class QResizeEvent;
class QSvgRenderer;
class QTouchEvent;
class QWheelEvent;

namespace lc::render {
class ICanvasRenderer;
}

namespace lc::qt {

// 白板画布：把 Qt 的鼠标 / 触摸 / 滚轮事件翻译成 core::PointerEvent，
// 再驱动 CanvasController，最后通过 ICanvasRenderer 绘制。
class CanvasWidget final : public QWidget {
public:
    explicit CanvasWidget(QWidget* parent = nullptr);
    ~CanvasWidget() override;

    core::Tool tool() const { return controller_.tool(); }
    void setTool(core::Tool tool);
    const core::Brush& brush() const { return controller_.brush(); }
    void setBrush(const core::Brush& brush) {
        controller_.setBrush(brush);
        update();
    }
    double eraserWidthScreen() const { return controller_.eraserWidthScreen(); }
    void setEraserWidthScreen(double width);
    void setMultiFingerWrite(bool enabled) {
        controller_.setMultiFingerWriteMode(enabled);
    }
    // 桌面模式：背景透明；穿透状态下清掉悬停预览，避免残留。
    void setDesktopOverlay(bool transparent, bool clickThrough);

    bool canUndo() const { return controller_.canUndo(); }
    bool canRedo() const { return controller_.canRedo(); }
    bool undo();
    bool redo();
    bool clearDocument();
    bool hasCommittedStrokes() const { return controller_.hasCommittedStrokes(); }

    // 工具、历史或内容状态变化时通知外层工具栏刷新按钮状态。
    std::function<void()> onStateChanged;

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void handleTouchEvent(QTouchEvent* event);
    void stepInertia();
    void syncInertiaTimer();
    void drawHintOverlay();
    void drawEraserPreview();
    void updateMouseCursor();
    void notifyStateChanged();
    double nowSeconds() const;

    core::CanvasController controller_;
    std::unique_ptr<render::ICanvasRenderer> renderer_;
    std::unique_ptr<QSvgRenderer> eraserArt_;

    QTimer inertiaTimer_;
    QElapsedTimer clock_;
    QElapsedTimer inertiaClock_;

    bool hoverValid_ = false;
    QPointF hoverPosition_;
    bool overlayMode_ = false;

    // 鼠标右键 / 中键拖动平移（双指手势的调试替代方式）。
    bool mousePanning_ = false;
    Qt::MouseButton mousePanButton_ = Qt::NoButton;
    QPointF lastMousePanPosition_;
    core::VelocityTracker mousePanVelocity_;
};

} // namespace lc::qt

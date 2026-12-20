#pragma once

#include "core/CanvasController.h"
#include "core/VelocityTracker.h"

#include <QElapsedTimer>
#include <QPointF>
#include <QTimer>
#include <QWidget>

#include <memory>

class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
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

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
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
    double nowSeconds() const;

    core::CanvasController controller_;
    std::unique_ptr<render::ICanvasRenderer> renderer_;

    QTimer inertiaTimer_;
    QElapsedTimer clock_;
    QElapsedTimer inertiaClock_;

    // 鼠标右键 / 中键拖动平移（双指手势的调试替代方式）。
    bool mousePanning_ = false;
    Qt::MouseButton mousePanButton_ = Qt::NoButton;
    QPointF lastMousePanPosition_;
    core::VelocityTracker mousePanVelocity_;
};

} // namespace lc::qt

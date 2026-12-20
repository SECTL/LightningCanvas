#include "qt/CanvasWidget.h"

#include "core/Eraser.h"
#include "qt/QtCanvasRenderer.h"
#include "qt/QtI18n.h"

#include <QColor>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QSvgRenderer>
#include <QTouchEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lc::qt {
namespace {

constexpr core::PointerId kMousePointerId = 0;

core::Vec2 toVec(const QPointF& point) {
    return {point.x(), point.y()};
}

// Qt 的 touch point id 从 0 开始，而 0 被鼠标占用；整体偏移 1 防止冲突。
core::PointerId pointerIdForTouch(const QEventPoint& point) {
    return static_cast<core::PointerId>(point.id()) + 1;
}

core::PointerEvent makeMouseEvent(core::PointerPhase phase, const QPointF& position, double time) {
    core::PointerEvent event;
    event.id = kMousePointerId;
    event.phase = phase;
    event.position = toVec(position);
    event.pressure = 1.0f;
    event.timeSeconds = time;
    event.kind = core::PointerKind::Mouse;
    return event;
}

} // namespace

CanvasWidget::CanvasWidget(QWidget* parent)
    : QWidget(parent)
    , renderer_(std::make_unique<QtCanvasRenderer>(this)) {
    setAttribute(Qt::WA_AcceptTouchEvents, true);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setContextMenuPolicy(Qt::PreventContextMenu);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setMinimumSize(480, 320);

    inertiaTimer_.setInterval(16);
    inertiaTimer_.setTimerType(Qt::PreciseTimer);
    connect(&inertiaTimer_, &QTimer::timeout, this, &CanvasWidget::stepInertia);

    clock_.start();
    inertiaClock_.start();
    eraserArt_ = std::make_unique<QSvgRenderer>(QStringLiteral(":/assets/eraser.svg"));
}

CanvasWidget::~CanvasWidget() = default;

void CanvasWidget::setTool(core::Tool tool) {
    controller_.setTool(tool);
    updateMouseCursor();
    update();
    notifyStateChanged();
}

void CanvasWidget::setEraserWidthScreen(double width) {
    controller_.setEraserWidthScreen(width);
    if (core::isEraserTool(controller_.tool())) {
        update();
    }
}

bool CanvasWidget::undo() {
    if (!controller_.undo()) {
        return false;
    }
    update();
    notifyStateChanged();
    return true;
}

bool CanvasWidget::redo() {
    if (!controller_.redo()) {
        return false;
    }
    update();
    notifyStateChanged();
    return true;
}

bool CanvasWidget::clearDocument() {
    if (!controller_.clearDocument()) {
        return false;
    }
    update();
    notifyStateChanged();
    return true;
}

void CanvasWidget::notifyStateChanged() {
    if (onStateChanged) {
        onStateChanged();
    }
}

void CanvasWidget::updateMouseCursor() {
    if (core::isEraserTool(controller_.tool())) {
        // 橡皮不显示系统箭头，由 drawEraserPreview() 画矩形/圆形黑板擦。
        setCursor(Qt::BlankCursor);
    } else {
        unsetCursor();
    }
}

double CanvasWidget::nowSeconds() const {
    return static_cast<double>(clock_.nsecsElapsed()) * 1e-9;
}

bool CanvasWidget::event(QEvent* event) {
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
        handleTouchEvent(static_cast<QTouchEvent*>(event));
        return true;
    case QEvent::TouchCancel:
        controller_.cancelAllPointers();
        syncInertiaTimer();
        update();
        return true;
    default:
        return QWidget::event(event);
    }
}

void CanvasWidget::handleTouchEvent(QTouchEvent* event) {
    const double time = nowSeconds();
    controller_.beginTouchFrame();

    for (const QEventPoint& point : event->points()) {
        if (point.id() < 0) {
            continue;
        }

        core::PointerEvent pointer;
        pointer.id = pointerIdForTouch(point);
        pointer.position = toVec(point.position());
        pointer.pressure = static_cast<float>(point.pressure());
        pointer.timeSeconds = time;
        pointer.kind = core::PointerKind::Touch;

        switch (point.state()) {
        case QEventPoint::Pressed:
            pointer.phase = core::PointerPhase::Down;
            controller_.handlePointerDown(pointer);
            break;
        case QEventPoint::Updated:
            pointer.phase = core::PointerPhase::Move;
            controller_.handlePointerMove(pointer);
            break;
        case QEventPoint::Released:
            pointer.phase = core::PointerPhase::Up;
            controller_.handlePointerUp(pointer);
            break;
        case QEventPoint::Stationary:
        case QEventPoint::Unknown:
            break;
        }
    }

    controller_.endTouchFrame();
    syncInertiaTimer();
    notifyStateChanged();
    update();
    event->accept();
}

void CanvasWidget::paintEvent(QPaintEvent*) {
    controller_.setViewportSize(width(), height());

    const core::Viewport& viewport = controller_.viewport();
    const double pixelsPerContentUnit =
        viewport.transform().scale() * devicePixelRatioF();

    renderer_->beginFrame(viewport, pixelsPerContentUnit);
    renderer_->clear();

    const core::Bounds visible = viewport.visibleContentBounds();
    if (controller_.useTileCache()) {
        // 只遍历屏幕可见 tile；只有脏 tile 才重建位图。
        const auto visibleTiles = core::TileCache::visibleTiles(visible);
        for (const core::TileKey& tile : visibleTiles) {
            if (!controller_.tileCache().hasTile(tile)) {
                continue;
            }

            if (controller_.tileCache().isDirty(tile)) {
                const core::Bounds tileBounds = core::TileCache::tileContentBounds(tile);
                const auto strokes = controller_.document().strokesIntersecting(tileBounds);
                renderer_->rebuildTile(tile, strokes);
                controller_.markTileClean(tile);
            } else {
                renderer_->drawTile(tile);
            }
        }
    } else {
        // 缩放手势进行中：tile 分辨率已经过时，暂时改用矢量路径。
        const auto strokes = controller_.document().strokesIntersecting(visible);
        for (const core::Stroke* stroke : strokes) {
            if (stroke != nullptr) {
                renderer_->drawStroke(*stroke);
            }
        }
    }

    for (const auto& entry : controller_.activeStrokes()) {
        renderer_->drawActiveStroke(entry.second);
    }

    renderer_->endFrame();

    if (core::isEraserTool(controller_.tool())) {
        drawEraserPreview();
    } else if (controller_.document().strokes().empty()
               && controller_.activeStrokes().empty()
               && !controller_.isTouchGestureActive()) {
        // 首次落笔前显示操作提示；开始书写后收起，避免遮挡演示内容。
        drawHintOverlay();
    }
}

void CanvasWidget::drawHintOverlay() {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QFont font = painter.font();
    font.setPointSizeF(9.5);
    painter.setFont(font);

    const QString text = uiText(i18n::Key::CanvasHint);
    const QFontMetrics metrics(font);
    const int flags = static_cast<int>(Qt::AlignLeft)
        | static_cast<int>(Qt::AlignTop)
        | static_cast<int>(Qt::TextWordWrap);
    const int margin = 12;
    const int maxTextWidth = std::max(160, std::min(width() - 2 * margin - 20, 620));
    const QRect textBounds = metrics.boundingRect(
        QRect(0, 0, maxTextWidth, 10000),
        flags,
        text);

    const int boxWidth = std::min(width() - 2 * margin, textBounds.width() + 20);
    const QRect box(margin, margin, boxWidth, textBounds.height() + 16);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 205));
    painter.drawRoundedRect(box, 7.0, 7.0);

    painter.setPen(QColor(105, 105, 105));
    painter.drawText(box.adjusted(10, 8, -10, -8), flags, text);
}

void CanvasWidget::drawEraserPreview() {
    if (!hoverValid_ || !core::isEraserTool(controller_.tool())) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const double width = std::max(1.0, controller_.eraserWidthScreen());

    if (controller_.tool() == core::Tool::EraserArea) {
        const double height = width * core::kAreaEraserHeightOverWidth;
        const QRectF target(
            hoverPosition_.x() - width * 0.5,
            hoverPosition_.y() - height * 0.5,
            width,
            height);
        if (eraserArt_ && eraserArt_->isValid()) {
            eraserArt_->render(&painter, target);
        } else {
            // 资源缺失时的兜底：至少还能看出橡皮宽度。
            painter.setPen(QPen(QColor(205, 205, 205, 220), 1.0));
            painter.setBrush(QColor(242, 238, 235));
            painter.drawRoundedRect(target, width * 0.1, width * 0.1);
        }
    } else {
        const QRectF circle(
            hoverPosition_.x() - width * 0.5,
            hoverPosition_.y() - width * 0.5,
            width,
            width);
        painter.setPen(QPen(QColor(55, 55, 55, 210), 1.2));
        painter.setBrush(QColor(120, 120, 120, 45));
        painter.drawEllipse(circle);
    }
}

void CanvasWidget::resizeEvent(QResizeEvent* event) {
    controller_.setViewportSize(width(), height());
    QWidget::resizeEvent(event);
}

void CanvasWidget::leaveEvent(QEvent* event) {
    hoverValid_ = false;
    QWidget::leaveEvent(event);
    if (core::isEraserTool(controller_.tool())) {
        update();
    }
}

void CanvasWidget::mousePressEvent(QMouseEvent* event) {
    if (controller_.isTouchGestureActive() || mousePanning_) {
        event->accept();
        return;
    }

    const double time = nowSeconds();

    if (event->button() == Qt::LeftButton) {
        controller_.handlePointerDown(
            makeMouseEvent(core::PointerPhase::Down, event->position(), time));
        syncInertiaTimer();
        update();
        event->accept();
        return;
    }

    if (event->button() == Qt::RightButton || event->button() == Qt::MiddleButton) {
        controller_.stopInertia();
        mousePanning_ = true;
        mousePanButton_ = event->button();
        lastMousePanPosition_ = event->position();
        mousePanVelocity_.reset();
        mousePanVelocity_.addSample(toVec(lastMousePanPosition_), time);
        syncInertiaTimer();
        update();
        event->accept();
        return;
    }

    event->ignore();
}

void CanvasWidget::mouseMoveEvent(QMouseEvent* event) {
    hoverValid_ = true;
    hoverPosition_ = event->position();

    if (mousePanning_ && (event->buttons() & mousePanButton_)) {
        const QPointF position = event->position();
        controller_.panBy(toVec(position) - toVec(lastMousePanPosition_));
        lastMousePanPosition_ = position;
        mousePanVelocity_.addSample(toVec(position), nowSeconds());
        update();
        event->accept();
        return;
    }

    if (event->buttons() & Qt::LeftButton) {
        controller_.handlePointerMove(
            makeMouseEvent(core::PointerPhase::Move, event->position(), nowSeconds()));
        update();
        event->accept();
        return;
    }

    if (core::isEraserTool(controller_.tool())) {
        update();
    }
    event->ignore();
}

void CanvasWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (mousePanning_ && event->button() == mousePanButton_) {
        const QPointF position = event->position();
        const double time = nowSeconds();
        controller_.panBy(toVec(position) - toVec(lastMousePanPosition_));
        lastMousePanPosition_ = position;
        mousePanVelocity_.addSample(toVec(position), time);
        const core::Vec2 velocity = mousePanVelocity_.velocity(time);

        mousePanning_ = false;
        mousePanButton_ = Qt::NoButton;
        controller_.startInertia(velocity);
        syncInertiaTimer();
        update();
        event->accept();
        return;
    }

    if (event->button() == Qt::LeftButton) {
        controller_.handlePointerUp(
            makeMouseEvent(core::PointerPhase::Up, event->position(), nowSeconds()));
        syncInertiaTimer();
        notifyStateChanged();
        update();
        event->accept();
        return;
    }

    event->ignore();
}

void CanvasWidget::wheelEvent(QWheelEvent* event) {
    if (controller_.isTouchGestureActive()) {
        event->ignore();
        return;
    }

    const QPointF position = event->position();
    const QPoint angle = event->angleDelta();
    bool changed = false;

    if (event->modifiers().testFlag(Qt::ShiftModifier)) {
        // Windows 在 Shift+滚轮 时可能把纵向滚轮报成横向滚轮，这里两个方向都接受。
        const int delta = std::abs(angle.y()) >= std::abs(angle.x()) ? angle.y() : angle.x();
        if (delta != 0) {
            const double radians =
                static_cast<double>(delta) / 120.0 * 15.0 * std::numbers::pi / 180.0;
            changed = controller_.rotateAt(toVec(position), radians);
        }
    } else if (angle.y() != 0) {
        // 一个标准滚轮刻度（120）约缩放 1.197 倍，手感接近常见白板软件。
        const double factor = std::pow(1.0015, static_cast<double>(angle.y()));
        changed = controller_.zoomAt(toVec(position), factor);
    }

    if (changed) {
        update();
    }
    event->accept();
}

void CanvasWidget::keyPressEvent(QKeyEvent* event) {
    if (event->matches(QKeySequence::Undo)) {
        (void)undo();
        event->accept();
        return;
    }
    if (event->matches(QKeySequence::Redo)) {
        (void)redo();
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_R && event->modifiers() == Qt::NoModifier) {
        mousePanning_ = false;
        mousePanButton_ = Qt::NoButton;
        controller_.resetView();
        syncInertiaTimer();
        update();
        event->accept();
        return;
    }

    QWidget::keyPressEvent(event);
}

void CanvasWidget::syncInertiaTimer() {
    if (controller_.inertiaActive()) {
        if (!inertiaTimer_.isActive()) {
            inertiaClock_.restart();
            inertiaTimer_.start();
        }
    } else if (inertiaTimer_.isActive()) {
        inertiaTimer_.stop();
    }
}

void CanvasWidget::stepInertia() {
    if (!controller_.inertiaActive()) {
        inertiaTimer_.stop();
        return;
    }

    const double dt = static_cast<double>(inertiaClock_.nsecsElapsed()) * 1e-9;
    inertiaClock_.restart();
    controller_.advanceInertia(dt);
    if (!controller_.inertiaActive()) {
        inertiaTimer_.stop();
    }
    update();
}

} // namespace lc::qt

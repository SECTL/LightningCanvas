#include "qt/QtCanvasRenderer.h"

#include <QColor>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QTransform>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace lc::qt {
namespace {

// tile 位图最大按 6 物理像素 / 内容单位渲染，避免极端放大时单张 tile
// 占掉过多内存；超过此倍率时继续放大已有位图，画面允许轻微变软。
constexpr double kMaxTileRasterScale = 6.0;
constexpr double kMinTileRasterScale = 0.01;

template <typename ForEachPoint>
void drawPointSequence(QPainter& painter, const core::Brush& brush, ForEachPoint&& forEachPoint) {
    QPainterPath path;
    core::Point firstPoint;
    bool hasFirst = false;
    bool hasLength = false;
    std::size_t pointCount = 0;

    forEachPoint([&](const core::Point& point) {
        if (!hasFirst) {
            path.moveTo(point.x, point.y);
            firstPoint = point;
            hasFirst = true;
        } else {
            path.lineTo(point.x, point.y);
            if (std::hypot(point.x - firstPoint.x, point.y - firstPoint.y) > 1e-9) {
                hasLength = true;
            }
        }
        ++pointCount;
    });

    if (pointCount == 0) {
        return;
    }

    const QColor color(
        static_cast<int>(brush.color.r),
        static_cast<int>(brush.color.g),
        static_cast<int>(brush.color.b),
        static_cast<int>(brush.color.a));
    const double width = std::max(brush.width, 0.1);

    painter.save();
    if (!hasLength) {
        // 单击或极短的笔迹也要留下一个圆点。
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(QPointF(firstPoint.x, firstPoint.y), width * 0.5, width * 0.5);
    } else {
        painter.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
    }
    painter.restore();
}

} // namespace

QtCanvasRenderer::QtCanvasRenderer(QWidget* target)
    : target_(target) {
}

QtCanvasRenderer::~QtCanvasRenderer() {
    endFrame();
}

void QtCanvasRenderer::beginFrame(const core::Viewport& viewport, double pixelsPerContentUnit) {
    if (painter_) {
        endFrame();
    }

    painter_ = std::make_unique<QPainter>(target_);
    painter_->setRenderHint(QPainter::Antialiasing, true);
    painter_->setRenderHint(QPainter::SmoothPixmapTransform, true);

    if (std::isfinite(pixelsPerContentUnit) && pixelsPerContentUnit > 0.0) {
        rasterScale_ = std::clamp(
            pixelsPerContentUnit,
            kMinTileRasterScale,
            kMaxTileRasterScale);
    } else {
        rasterScale_ = 1.0;
    }

    const core::Transform2D& transform = viewport.transform();
    const double c = std::cos(transform.rotation());
    const double s = std::sin(transform.rotation());
    const double k = transform.scale();
    const core::Vec2 translation = transform.translation();

    // 与 core::Transform2D 的公式保持一致：screen = R(angle) * (content * scale) + translation。
    painter_->setTransform(QTransform(
        k * c, k * s,
        -k * s, k * c,
        translation.x, translation.y));
}

void QtCanvasRenderer::clear() {
    if (!painter_) {
        return;
    }

    painter_->save();
    painter_->resetTransform();
    painter_->setCompositionMode(QPainter::CompositionMode_Source);
    painter_->fillRect(
        target_->rect(),
        // Windows 的分层窗口会按像素 alpha 做命中测试：完全透明的像素会把
        // 鼠标事件漏到下层。批注状态需要整个覆盖层都能接收输入，所以清成
        // 肉眼不可见的 1/255 黑色，而不是 alpha=0。
        transparentBackground_ ? QColor(0, 0, 0, 1) : QColor(Qt::white));
    painter_->restore();
}

void QtCanvasRenderer::setTransparentBackground(bool transparent) {
    transparentBackground_ = transparent;
}

QPixmap QtCanvasRenderer::buildTileImage(
    const core::TileKey& tile,
    const std::vector<const core::Stroke*>& strokes) const {
    const core::Bounds bounds = core::TileCache::tileContentBounds(tile);
    const int pixelSize = std::max(
        1,
        static_cast<int>(std::lround(core::kTileSize * rasterScale_)));

    QImage image(pixelSize, pixelSize, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QPainter tilePainter(&image);
    tilePainter.setRenderHint(QPainter::Antialiasing, true);

    // 先在设备像素坐标中裁剪到整张 tile，再设置 内容坐标 -> tile 像素 的变换。
    tilePainter.setClipRect(QRectF(0.0, 0.0, pixelSize, pixelSize));
    const double scale = static_cast<double>(pixelSize) / core::kTileSize;
    tilePainter.setTransform(QTransform(
        scale, 0.0,
        0.0, scale,
        -bounds.minX * scale, -bounds.minY * scale));

    for (const core::Stroke* stroke : strokes) {
        if (stroke == nullptr) {
            continue;
        }
        drawPointSequence(
            tilePainter,
            stroke->brush,
            [stroke](auto&& visit) {
                for (const core::Point& point : stroke->points) {
                    visit(point);
                }
            });
    }
    tilePainter.end();

    return QPixmap::fromImage(image);
}

void QtCanvasRenderer::rebuildTile(
    const core::TileKey& tile,
    const std::vector<const core::Stroke*>& strokes) {
    if (!painter_) {
        return;
    }

    QPixmap tilePixmap = buildTileImage(tile, strokes);
    const auto [it, inserted] = tiles_.insert_or_assign(tile, std::move(tilePixmap));
    (void)inserted;
    drawTileImage(tile, it->second);
}

void QtCanvasRenderer::drawTileImage(const core::TileKey& tile, const QPixmap& pixmap) {
    if (!painter_ || pixmap.isNull()) {
        return;
    }

    const core::Bounds bounds = core::TileCache::tileContentBounds(tile);
    painter_->drawPixmap(
        QRectF(bounds.minX, bounds.minY, bounds.width(), bounds.height()),
        pixmap,
        QRectF(0.0, 0.0, pixmap.width(), pixmap.height()));
}

void QtCanvasRenderer::drawTile(const core::TileKey& tile) {
    const auto it = tiles_.find(tile);
    if (it != tiles_.end()) {
        drawTileImage(tile, it->second);
    }
}

void QtCanvasRenderer::drawStroke(const core::Stroke& stroke) {
    if (!painter_) {
        return;
    }
    drawPointSequence(
        *painter_,
        stroke.brush,
        [&stroke](auto&& visit) {
            for (const core::Point& point : stroke.points) {
                visit(point);
            }
        });
}

void QtCanvasRenderer::drawActiveStroke(const core::ActiveStroke& stroke) {
    if (!painter_) {
        return;
    }
    drawPointSequence(
        *painter_,
        stroke.brush(),
        [&stroke](auto&& visit) {
            stroke.forEachPoint(visit);
        });
}

void QtCanvasRenderer::endFrame() {
    if (painter_) {
        painter_->end();
        painter_.reset();
    }
}

} // namespace lc::qt

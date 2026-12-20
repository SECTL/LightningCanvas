#include "core/Eraser.h"

#include <algorithm>
#include <cstddef>
#include <cmath>

namespace lc::core {
namespace {

constexpr double kGeometryEps = 1e-9;

// 线段是否与闭矩形相交（Liang-Barsky 裁剪）。零长度线段也会被正确处理。
bool segmentIntersectsRect(const Vec2& a, const Vec2& b, const Bounds& rect) {
    double t0 = 0.0;
    double t1 = 1.0;
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;

    const auto clip = [&](double p, double q) {
        if (std::abs(p) <= 1e-15) {
            return q >= 0.0;
        }
        const double r = q / p;
        if (p < 0.0) {
            if (r > t1) {
                return false;
            }
            if (r > t0) {
                t0 = r;
            }
        } else {
            if (r < t0) {
                return false;
            }
            if (r < t1) {
                t1 = r;
            }
        }
        return true;
    };

    return clip(-dx, a.x - rect.minX)
        && clip(dx, rect.maxX - a.x)
        && clip(-dy, a.y - rect.minY)
        && clip(dy, rect.maxY - a.y)
        && t0 <= t1;
}

double cross(const Vec2& a, const Vec2& b) {
    return a.x * b.y - a.y * b.x;
}

double orientation(const Vec2& a, const Vec2& b, const Vec2& c) {
    return cross(b - a, c - a);
}

bool onSegment(const Vec2& a, const Vec2& b, const Vec2& point) {
    const double minX = std::min(a.x, b.x) - kGeometryEps;
    const double maxX = std::max(a.x, b.x) + kGeometryEps;
    const double minY = std::min(a.y, b.y) - kGeometryEps;
    const double maxY = std::max(a.y, b.y) + kGeometryEps;
    return point.x >= minX && point.x <= maxX && point.y >= minY && point.y <= maxY;
}

bool segmentsIntersect(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d) {
    const double o1 = orientation(a, b, c);
    const double o2 = orientation(a, b, d);
    const double o3 = orientation(c, d, a);
    const double o4 = orientation(c, d, b);

    if (((o1 > kGeometryEps && o2 < -kGeometryEps)
            || (o1 < -kGeometryEps && o2 > kGeometryEps))
        && ((o3 > kGeometryEps && o4 < -kGeometryEps)
            || (o3 < -kGeometryEps && o4 > kGeometryEps))) {
        return true;
    }

    if (std::abs(o1) <= kGeometryEps && onSegment(a, b, c)) {
        return true;
    }
    if (std::abs(o2) <= kGeometryEps && onSegment(a, b, d)) {
        return true;
    }
    if (std::abs(o3) <= kGeometryEps && onSegment(c, d, a)) {
        return true;
    }
    if (std::abs(o4) <= kGeometryEps && onSegment(c, d, b)) {
        return true;
    }
    return false;
}

double pointSegmentDistanceSquared(const Vec2& point, const Vec2& a, const Vec2& b) {
    const Vec2 ab = b - a;
    const double lengthSquared = ab.lengthSquared();
    if (lengthSquared <= kGeometryEps) {
        return (point - a).lengthSquared();
    }

    const double t = std::clamp(
        ((point.x - a.x) * ab.x + (point.y - a.y) * ab.y) / lengthSquared,
        0.0,
        1.0);
    const Vec2 projection = a + ab * t;
    return (point - projection).lengthSquared();
}

double segmentSegmentDistanceSquared(
    const Vec2& a,
    const Vec2& b,
    const Vec2& c,
    const Vec2& d) {
    if (segmentsIntersect(a, b, c, d)) {
        return 0.0;
    }
    return std::min(
        std::min(
            pointSegmentDistanceSquared(a, c, d),
            pointSegmentDistanceSquared(b, c, d)),
        std::min(
            pointSegmentDistanceSquared(c, a, b),
            pointSegmentDistanceSquared(d, a, b)));
}

Vec2 toScreen(const Transform2D& transform, const Point& point) {
    return transform.map({point.x, point.y});
}

} // namespace

AreaEraseResult Eraser::eraseArea(
    const Stroke& stroke,
    const Transform2D& transform,
    const Vec2& eraserFromScreen,
    const Vec2& eraserToScreen,
    double eraserWidthScreen) {
    AreaEraseResult result;
    if (stroke.points.empty()) {
        return result;
    }

    const double halfWidth = std::max(0.0, eraserWidthScreen) * 0.5;
    const double halfHeight = halfWidth * kAreaEraserHeightOverWidth;
    std::vector<char> removed(stroke.points.size(), 0);
    bool anyRemoved = false;

    for (std::size_t i = 0; i < stroke.points.size(); ++i) {
        const Vec2 screenPoint = toScreen(transform, stroke.points[i]);
        const Bounds rectangle{
            screenPoint.x - halfWidth,
            screenPoint.y - halfHeight,
            screenPoint.x + halfWidth,
            screenPoint.y + halfHeight,
        };
        if (segmentIntersectsRect(eraserFromScreen, eraserToScreen, rectangle)) {
            removed[i] = 1;
            anyRemoved = true;
        }
    }

    if (!anyRemoved) {
        return result;
    }

    result.changed = true;

    std::size_t i = 0;
    while (i < stroke.points.size()) {
        while (i < stroke.points.size() && removed[i] != 0) {
            ++i;
        }
        const std::size_t begin = i;
        while (i < stroke.points.size() && removed[i] == 0) {
            ++i;
        }
        if (begin == i) {
            continue;
        }

        Stroke piece;
        piece.id = 0;
        piece.layerId = stroke.layerId;
        piece.brush = stroke.brush;
        piece.startTimeMs = stroke.startTimeMs;
        piece.points.assign(
            stroke.points.begin() + static_cast<std::ptrdiff_t>(begin),
            stroke.points.begin() + static_cast<std::ptrdiff_t>(i));
        piece.bbox = strokeBounds(piece.points, piece.brush);
        result.pieces.push_back(std::move(piece));
    }

    return result;
}

bool Eraser::lineHitsStroke(
    const Stroke& stroke,
    const Transform2D& transform,
    const Vec2& eraserFromScreen,
    const Vec2& eraserToScreen,
    double eraserWidthScreen) {
    if (stroke.points.empty()) {
        return false;
    }

    const double radius = std::max(0.0, eraserWidthScreen) * 0.5;
    const double radiusSquared = radius * radius;

    Vec2 previous = toScreen(transform, stroke.points.front());
    if (stroke.points.size() == 1) {
        return pointSegmentDistanceSquared(previous, eraserFromScreen, eraserToScreen)
            <= radiusSquared + kGeometryEps;
    }

    for (std::size_t i = 1; i < stroke.points.size(); ++i) {
        const Vec2 current = toScreen(transform, stroke.points[i]);
        if (segmentSegmentDistanceSquared(
                previous,
                current,
                eraserFromScreen,
                eraserToScreen)
            <= radiusSquared + kGeometryEps) {
            return true;
        }
        previous = current;
    }

    return false;
}

} // namespace lc::core

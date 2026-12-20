#include "core/Eraser.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <vector>

namespace lc::core {
namespace {

constexpr double kGeometryEps = 1e-9;
constexpr int kFootprintArcSegments = 4;

using Polygon = std::vector<Vec2>;

double cross(const Vec2& a, const Vec2& b) {
    return a.x * b.y - a.y * b.x;
}

double orientation(const Vec2& a, const Vec2& b, const Vec2& c) {
    return cross(b - a, c - a);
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

Point interpolatePoint(const Point& a, const Point& b, double t) {
    Point point;
    point.x = a.x + (b.x - a.x) * t;
    point.y = a.y + (b.y - a.y) * t;
    point.pressure = static_cast<float>(
        static_cast<double>(a.pressure)
        + (static_cast<double>(b.pressure) - static_cast<double>(a.pressure)) * t);
    const double time = static_cast<double>(a.timeMs)
        + (static_cast<double>(b.timeMs) - static_cast<double>(a.timeMs)) * t;
    point.timeMs = static_cast<std::uint32_t>(std::llround(std::clamp(
        time,
        0.0,
        static_cast<double>(std::numeric_limits<std::uint32_t>::max()))));
    return point;
}

Polygon convexHull(Polygon points) {
    if (points.size() <= 1) {
        return points;
    }

    std::sort(points.begin(), points.end(), [](const Vec2& a, const Vec2& b) {
        if (a.x != b.x) {
            return a.x < b.x;
        }
        return a.y < b.y;
    });
    points.erase(
        std::unique(points.begin(), points.end(), [](const Vec2& a, const Vec2& b) {
            return std::abs(a.x - b.x) <= kGeometryEps
                && std::abs(a.y - b.y) <= kGeometryEps;
        }),
        points.end());
    if (points.size() <= 2) {
        return points;
    }

    Polygon lower;
    lower.reserve(points.size());
    for (const Vec2& point : points) {
        while (lower.size() >= 2
               && orientation(lower[lower.size() - 2], lower.back(), point) <= kGeometryEps) {
            lower.pop_back();
        }
        lower.push_back(point);
    }

    Polygon upper;
    upper.reserve(points.size());
    for (auto it = points.rbegin(); it != points.rend(); ++it) {
        while (upper.size() >= 2
               && orientation(upper[upper.size() - 2], upper.back(), *it) <= kGeometryEps) {
            upper.pop_back();
        }
        upper.push_back(*it);
    }

    lower.pop_back();
    upper.pop_back();
    lower.insert(lower.end(), upper.begin(), upper.end());

    double areaTwice = 0.0;
    for (std::size_t i = 0; i < lower.size(); ++i) {
        areaTwice += cross(lower[i], lower[(i + 1) % lower.size()]);
    }
    if (areaTwice < 0.0) {
        std::reverse(lower.begin(), lower.end());
    }
    return lower;
}

Polygon makeFootprintPolygon(
    const Vec2& center,
    double halfWidth,
    double halfHeight,
    double cornerRadius) {
    const double radius = std::clamp(cornerRadius, 0.0, std::min(halfWidth, halfHeight));
    const double halfPi = std::numbers::pi / 2.0;

    struct Arc {
        Vec2 center;
        double start;
        double end;
    };
    const Arc arcs[4] = {
        {{center.x + halfWidth - radius, center.y - halfHeight + radius}, -halfPi, 0.0},
        {{center.x + halfWidth - radius, center.y + halfHeight - radius}, 0.0, halfPi},
        {{center.x - halfWidth + radius, center.y + halfHeight - radius}, halfPi, 2.0 * halfPi},
        {{center.x - halfWidth + radius, center.y - halfHeight + radius}, 2.0 * halfPi, 3.0 * halfPi},
    };

    Polygon points;
    points.reserve(4 * (kFootprintArcSegments + 1));
    for (const Arc& arc : arcs) {
        for (int i = 0; i <= kFootprintArcSegments; ++i) {
            const double t = static_cast<double>(i) / static_cast<double>(kFootprintArcSegments);
            const double angle = arc.start + (arc.end - arc.start) * t;
            points.push_back({
                arc.center.x + std::cos(angle) * radius,
                arc.center.y + std::sin(angle) * radius,
            });
        }
    }
    return convexHull(std::move(points));
}

bool pointInConvexPolygon(const Vec2& point, const Polygon& polygon) {
    if (polygon.size() < 3) {
        return false;
    }
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2& a = polygon[i];
        const Vec2& b = polygon[(i + 1) % polygon.size()];
        if (orientation(a, b, point) < -kGeometryEps) {
            return false;
        }
    }
    return true;
}

// 返回线段 A→B 落在凸多边形内部的参数区间 [tEnter, tExit]。
// 多边形必须是逆时针顺序，使用半平面裁剪（Liang-Barsky 的凸多边形版本）。
bool clipSegmentToConvexPolygon(
    const Vec2& a,
    const Vec2& b,
    const Polygon& polygon,
    double& tEnter,
    double& tExit) {
    if (polygon.size() < 3) {
        return false;
    }

    tEnter = 0.0;
    tExit = 1.0;
    const Vec2 direction = b - a;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2& edgeStart = polygon[i];
        const Vec2 edge = polygon[(i + 1) % polygon.size()] - edgeStart;
        const double startValue = cross(edge, a - edgeStart);
        const double slope = cross(edge, direction);

        if (std::abs(slope) <= kGeometryEps) {
            if (startValue < -kGeometryEps) {
                return false;
            }
            continue;
        }

        const double t = -startValue / slope;
        if (slope > 0.0) {
            tEnter = std::max(tEnter, t);
        } else {
            tExit = std::min(tExit, t);
        }
        if (tEnter > tExit) {
            return false;
        }
    }

    tEnter = std::clamp(tEnter, 0.0, 1.0);
    tExit = std::clamp(tExit, 0.0, 1.0);
    return tEnter <= tExit;
}

} // namespace

std::vector<Vec2> Eraser::areaSweepPolygon(
    const Vec2& eraserFromScreen,
    const Vec2& eraserToScreen,
    double eraserWidthScreen) {
    if (!(eraserWidthScreen > 0.0)) {
        return {};
    }

    const double halfWidth = eraserWidthScreen * 0.5;
    const double halfHeight = halfWidth * kAreaEraserHeightOverWidth;
    const double cornerRadius = eraserWidthScreen * kAreaEraserCornerRadiusOverWidth;

    Polygon points = makeFootprintPolygon(
        eraserFromScreen,
        halfWidth,
        halfHeight,
        cornerRadius);
    const Polygon endFootprint = makeFootprintPolygon(
        eraserToScreen,
        halfWidth,
        halfHeight,
        cornerRadius);
    points.insert(points.end(), endFootprint.begin(), endFootprint.end());
    return convexHull(std::move(points));
}

AreaEraseResult Eraser::eraseArea(
    const Stroke& stroke,
    const Transform2D& transform,
    const std::vector<Vec2>& sweepPolygonScreen) {
    AreaEraseResult result;
    const std::size_t count = stroke.points.size();
    if (count == 0 || sweepPolygonScreen.size() < 3) {
        return result;
    }

    const Polygon& polygon = sweepPolygonScreen;

    if (count == 1) {
        if (pointInConvexPolygon(toScreen(transform, stroke.points.front()), polygon)) {
            result.changed = true;
        }
        return result;
    }

    std::vector<Vec2> screenPoints(count);
    double strokeMinX = std::numeric_limits<double>::infinity();
    double strokeMinY = std::numeric_limits<double>::infinity();
    double strokeMaxX = -std::numeric_limits<double>::infinity();
    double strokeMaxY = -std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < count; ++i) {
        screenPoints[i] = toScreen(transform, stroke.points[i]);
        strokeMinX = std::min(strokeMinX, screenPoints[i].x);
        strokeMinY = std::min(strokeMinY, screenPoints[i].y);
        strokeMaxX = std::max(strokeMaxX, screenPoints[i].x);
        strokeMaxY = std::max(strokeMaxY, screenPoints[i].y);
    }

    double polygonMinX = polygon.front().x;
    double polygonMinY = polygon.front().y;
    double polygonMaxX = polygon.front().x;
    double polygonMaxY = polygon.front().y;
    for (const Vec2& point : polygon) {
        polygonMinX = std::min(polygonMinX, point.x);
        polygonMinY = std::min(polygonMinY, point.y);
        polygonMaxX = std::max(polygonMaxX, point.x);
        polygonMaxY = std::max(polygonMaxY, point.y);
    }

    if (strokeMaxX < polygonMinX - kGeometryEps
        || strokeMinX > polygonMaxX + kGeometryEps
        || strokeMaxY < polygonMinY - kGeometryEps
        || strokeMinY > polygonMaxY + kGeometryEps) {
        return result;
    }

    std::vector<Point> current;
    auto finishPiece = [&]() {
        if (current.size() >= 2) {
            Stroke piece;
            piece.layerId = stroke.layerId;
            piece.brush = stroke.brush;
            piece.startTimeMs = stroke.startTimeMs;
            piece.points = std::move(current);
            piece.bbox = strokeBounds(piece.points, piece.brush);
            result.pieces.push_back(std::move(piece));
        }
        current.clear();
    };

    auto pointsClose = [](const Point& a, const Point& b) {
        return std::abs(a.x - b.x) <= kGeometryEps
            && std::abs(a.y - b.y) <= kGeometryEps;
    };

    auto appendInterval = [&](std::size_t segmentIndex, double tStart, double tEnd) {
        if (tEnd - tStart <= kGeometryEps) {
            return;
        }
        const Point& a = stroke.points[segmentIndex];
        const Point& b = stroke.points[segmentIndex + 1];
        const Point start = tStart <= kGeometryEps ? a : interpolatePoint(a, b, tStart);
        const Point end = tEnd >= 1.0 - kGeometryEps ? b : interpolatePoint(a, b, tEnd);

        if (current.empty()) {
            current.push_back(start);
        } else if (!pointsClose(current.back(), start)) {
            finishPiece();
            current.push_back(start);
        }
        if (!pointsClose(current.back(), end)) {
            current.push_back(end);
        }
    };

    for (std::size_t i = 0; i + 1 < count; ++i) {
        double tEnter = 0.0;
        double tExit = 1.0;
        const bool intersects = clipSegmentToConvexPolygon(
            screenPoints[i],
            screenPoints[i + 1],
            polygon,
            tEnter,
            tExit);
        if (!intersects || tExit - tEnter <= kGeometryEps) {
            appendInterval(i, 0.0, 1.0);
            continue;
        }

        result.changed = true;
        if (tEnter > kGeometryEps) {
            appendInterval(i, 0.0, tEnter);
        }
        finishPiece();
        if (tExit < 1.0 - kGeometryEps) {
            appendInterval(i, tExit, 1.0);
        }
    }

    finishPiece();
    if (!result.changed) {
        result.pieces.clear();
    }
    return result;
}

AreaEraseResult Eraser::eraseArea(
    const Stroke& stroke,
    const Transform2D& transform,
    const Vec2& eraserFromScreen,
    const Vec2& eraserToScreen,
    double eraserWidthScreen) {
    return eraseArea(
        stroke,
        transform,
        areaSweepPolygon(eraserFromScreen, eraserToScreen, eraserWidthScreen));
}

bool Eraser::lineHitsStroke(
    const Stroke& stroke,
    const Transform2D& transform,
    const Vec2& eraserFromScreen,
    const Vec2& eraserToScreen) {
    if (stroke.points.empty()) {
        return false;
    }

    // 普通鼠标指针的热点就是箭头尖端。让它碰到“可见墨迹”即可命中：
    // 屏幕上的笔宽 = brush.width * 缩放，允许的容差就是半个笔宽。
    // 这里刻意不使用橡皮滑条的粗细；线擦只认指针尖端。
    const double renderedHalfWidth = std::max(stroke.brush.width, 0.1)
        * transform.scale() * 0.5;
    const double toleranceSquared = renderedHalfWidth * renderedHalfWidth;

    Vec2 previous = toScreen(transform, stroke.points.front());
    if (stroke.points.size() == 1) {
        return pointSegmentDistanceSquared(previous, eraserFromScreen, eraserToScreen)
            <= toleranceSquared + kGeometryEps;
    }

    for (std::size_t i = 1; i < stroke.points.size(); ++i) {
        const Vec2 current = toScreen(transform, stroke.points[i]);
        if (segmentSegmentDistanceSquared(
                previous,
                current,
                eraserFromScreen,
                eraserToScreen)
            <= toleranceSquared + kGeometryEps) {
            return true;
        }
        previous = current;
    }

    return false;
}

} // namespace lc::core

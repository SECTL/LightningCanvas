#include "core/Bounds.h"

#include <algorithm>

namespace lc::core {

Bounds Bounds::fromPoints(const std::vector<Point>& points, double margin) {
    if (points.empty()) {
        return {};
    }

    double minX = points.front().x;
    double maxX = points.front().x;
    double minY = points.front().y;
    double maxY = points.front().y;
    for (const Point& point : points) {
        minX = std::min(minX, point.x);
        maxX = std::max(maxX, point.x);
        minY = std::min(minY, point.y);
        maxY = std::max(maxY, point.y);
    }

    return {minX - margin, minY - margin, maxX + margin, maxY + margin};
}

bool Bounds::intersects(const Bounds& other) const {
    return minX <= other.maxX && maxX >= other.minX
        && minY <= other.maxY && maxY >= other.minY;
}

Bounds Bounds::expanded(double margin) const {
    return {minX - margin, minY - margin, maxX + margin, maxY + margin};
}

} // namespace lc::core

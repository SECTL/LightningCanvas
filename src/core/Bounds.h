#pragma once

#include "core/Point.h"
#include "core/Vec2.h"

#include <vector>

namespace lc::core {

// 内容坐标中的轴对齐包围盒（AABB）。
struct Bounds {
    double minX = 0.0;
    double minY = 0.0;
    double maxX = 0.0;
    double maxY = 0.0;

    static Bounds fromPoints(const std::vector<Point>& points, double margin);

    double width() const { return maxX - minX; }
    double height() const { return maxY - minY; }
    Vec2 center() const { return {(minX + maxX) * 0.5, (minY + maxY) * 0.5}; }

    bool intersects(const Bounds& other) const;
    Bounds expanded(double margin) const;
};

} // namespace lc::core

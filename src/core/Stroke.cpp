#include "core/Stroke.h"

namespace lc::core {

Bounds strokeBounds(const std::vector<Point>& points, const Brush& brush) {
    const double margin = brush.width * 0.5 + 1.0;
    return Bounds::fromPoints(points, margin);
}

} // namespace lc::core

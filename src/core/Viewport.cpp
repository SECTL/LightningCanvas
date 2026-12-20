#include "core/Viewport.h"

#include <algorithm>

namespace lc::core {

void Viewport::setScreenSize(double width, double height) {
    screenSize_ = {std::max(0.0, width), std::max(0.0, height)};
}

Vec2 Viewport::screenToContent(const Vec2& screen) const {
    return transform_.inverseMap(screen);
}

Vec2 Viewport::contentToScreen(const Vec2& content) const {
    return transform_.map(content);
}

Bounds Viewport::visibleContentBounds() const {
    const Vec2 corners[] = {
        transform_.inverseMap({0.0, 0.0}),
        transform_.inverseMap({screenSize_.x, 0.0}),
        transform_.inverseMap({screenSize_.x, screenSize_.y}),
        transform_.inverseMap({0.0, screenSize_.y}),
    };

    Bounds bounds{corners[0].x, corners[0].y, corners[0].x, corners[0].y};
    for (const Vec2& corner : corners) {
        bounds.minX = std::min(bounds.minX, corner.x);
        bounds.minY = std::min(bounds.minY, corner.y);
        bounds.maxX = std::max(bounds.maxX, corner.x);
        bounds.maxY = std::max(bounds.maxY, corner.y);
    }
    return bounds;
}

} // namespace lc::core

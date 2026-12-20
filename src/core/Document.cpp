#include "core/Document.h"

#include <utility>

namespace lc::core {

StrokeId Document::allocateStrokeId() {
    return nextId_++;
}

void Document::addStroke(Stroke stroke) {
    const StrokeId id = stroke.id;
    strokes_.push_back(std::move(stroke));
    index_[id] = strokes_.size() - 1;
}

const Stroke* Document::findStroke(StrokeId id) const {
    const auto it = index_.find(id);
    if (it == index_.end()) {
        return nullptr;
    }
    return &strokes_[it->second];
}

std::vector<const Stroke*> Document::strokesIntersecting(const Bounds& bounds) const {
    std::vector<const Stroke*> result;
    for (const Stroke& stroke : strokes_) {
        if (stroke.bbox.intersects(bounds)) {
            result.push_back(&stroke);
        }
    }
    return result;
}

} // namespace lc::core

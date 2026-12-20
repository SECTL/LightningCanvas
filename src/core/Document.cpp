#include "core/Document.h"

#include <iterator>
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

bool Document::replaceRange(
    std::size_t index,
    std::size_t removeCount,
    std::vector<Stroke> replacement) {
    if (index > strokes_.size() || removeCount > strokes_.size() - index) {
        return false;
    }

    strokes_.erase(
        strokes_.begin() + static_cast<std::ptrdiff_t>(index),
        strokes_.begin() + static_cast<std::ptrdiff_t>(index + removeCount));
    strokes_.insert(
        strokes_.begin() + static_cast<std::ptrdiff_t>(index),
        std::make_move_iterator(replacement.begin()),
        std::make_move_iterator(replacement.end()));
    rebuildIndex();
    return true;
}

void Document::rebuildIndex() {
    index_.clear();
    index_.reserve(strokes_.size());
    for (std::size_t i = 0; i < strokes_.size(); ++i) {
        index_[strokes_[i].id] = i;
    }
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

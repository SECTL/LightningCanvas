#include "core/ActiveStroke.h"

namespace lc::core {

ActiveStroke::ActiveStroke(StrokeId id, LayerId layerId, Brush brush, std::int64_t startTimeMs)
    : id_(id)
    , layerId_(layerId)
    , brush_(brush)
    , startTimeMs_(startTimeMs) {
}

void ActiveStroke::append(const Point& point) {
    if (chunks_.empty() || chunks_.back().size() == kChunkSize) {
        chunks_.emplace_back();
        chunks_.back().reserve(kChunkSize);
    }
    chunks_.back().push_back(point);
    ++pointCount_;
}

Stroke ActiveStroke::finish() const {
    Stroke stroke;
    stroke.id = id_;
    stroke.layerId = layerId_;
    stroke.brush = brush_;
    stroke.startTimeMs = startTimeMs_;
    stroke.points.reserve(pointCount_);
    for (const std::vector<Point>& chunk : chunks_) {
        stroke.points.insert(stroke.points.end(), chunk.begin(), chunk.end());
    }
    stroke.bbox = strokeBounds(stroke.points, stroke.brush);
    return stroke;
}

} // namespace lc::core

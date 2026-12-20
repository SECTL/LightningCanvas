#pragma once

#include "core/Stroke.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace lc::core {

// 正在书写的活跃笔迹：按 chunk 存储以降低频繁追加时的内存搬移，
// 抬笔后由 finish() 压平成正式 Stroke。
class ActiveStroke {
public:
    static constexpr std::size_t kChunkSize = 256;

    ActiveStroke(StrokeId id, LayerId layerId, Brush brush, std::int64_t startTimeMs);

    void append(const Point& point);

    bool empty() const { return pointCount_ == 0; }
    std::size_t pointCount() const { return pointCount_; }
    std::size_t chunkCount() const { return chunks_.size(); }

    StrokeId id() const { return id_; }
    LayerId layerId() const { return layerId_; }
    const Brush& brush() const { return brush_; }
    std::int64_t startTimeMs() const { return startTimeMs_; }

    template <typename Function>
    void forEachPoint(Function&& function) const {
        for (const std::vector<Point>& chunk : chunks_) {
            for (const Point& point : chunk) {
                function(point);
            }
        }
    }

    Stroke finish() const;

private:
    StrokeId id_;
    LayerId layerId_;
    Brush brush_;
    std::int64_t startTimeMs_;
    std::vector<std::vector<Point>> chunks_;
    std::size_t pointCount_ = 0;
};

} // namespace lc::core

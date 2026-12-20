#pragma once

#include "core/Bounds.h"
#include "core/Brush.h"
#include "core/Point.h"

#include <cstdint>
#include <vector>

namespace lc::core {

using StrokeId = std::uint64_t;
using LayerId = std::uint32_t;
inline constexpr LayerId kDefaultLayerId = 0;

// 已完成的笔迹。points 是连续存储的正式数据。
struct Stroke {
    StrokeId id = 0;
    LayerId layerId = kDefaultLayerId;
    Brush brush;
    Bounds bbox;
    std::vector<Point> points;
    std::int64_t startTimeMs = 0;
};

// 笔迹的可见包围盒。额外留 1 个内容单位给抗锯齿边缘。
Bounds strokeBounds(const std::vector<Point>& points, const Brush& brush);

} // namespace lc::core

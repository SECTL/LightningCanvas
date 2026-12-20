#pragma once

#include <cstdint>

namespace lc::core {

// 所有几何数据统一使用“内容坐标”；屏幕坐标只出现在渲染适配层。
struct Point {
    double x = 0.0;
    double y = 0.0;
    float pressure = 1.0f;      // 0.0 - 1.0；鼠标和普通触摸默认 1.0
    std::uint32_t timeMs = 0;   // 相对本笔起点的毫秒数
};

} // namespace lc::core

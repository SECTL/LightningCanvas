#pragma once

#include <cstdint>

namespace lc::core {

struct Color {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;
};

// 画笔属性。width 使用内容坐标单位，因此缩放画布时笔迹会一起缩放。
struct Brush {
    Color color;
    double width = 3.0;
};

} // namespace lc::core

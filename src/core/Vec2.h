#pragma once

#include <cmath>

namespace lc::core {

// 二维向量 / 未附带压力与时间信息的坐标。
// 笔迹采样点用 Point，几何计算和屏幕坐标用 Vec2。
struct Vec2 {
    double x = 0.0;
    double y = 0.0;

    Vec2 operator+(const Vec2& other) const { return {x + other.x, y + other.y}; }
    Vec2 operator-(const Vec2& other) const { return {x - other.x, y - other.y}; }
    Vec2 operator*(double scalar) const { return {x * scalar, y * scalar}; }
    Vec2 operator/(double scalar) const { return {x / scalar, y / scalar}; }

    Vec2& operator+=(const Vec2& other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    Vec2& operator-=(const Vec2& other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    double length() const { return std::hypot(x, y); }
    double lengthSquared() const { return x * x + y * y; }
};

inline Vec2 operator*(double scalar, const Vec2& value) {
    return value * scalar;
}

} // namespace lc::core

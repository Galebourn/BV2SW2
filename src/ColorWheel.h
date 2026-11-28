#pragma once

#include <algorithm>
#include <cmath>
#include "Color.h"

struct ColorWheelValue
{
    float hue, saturation, value;
};

constexpr int colorWheelRadius = 112;
constexpr int colorWheelInnerRadius = 86;
constexpr int colorSquareHalf = 52;

inline float wheelHue(float x, float y)
{
    const float degrees = std::atan2(x, -y) * 57.2957795f;
    return degrees < 0 ? degrees + 360 : degrees;
}

inline float colorUnit(float value)
{
    return std::max(0.0f, std::min(1.0f, value));
}

inline Color wheelColor(ColorWheelValue hsv)
{
    const float sector = hsv.hue / 60.0f;
    const float c = hsv.value * hsv.saturation;
    const float x = c * (1 - std::abs(std::fmod(sector, 2.0f) - 1));
    const float m = hsv.value - c;
    const float rgb[][3] = {{c,x,0},{x,c,0},{0,c,x},{0,x,c},{x,0,c},{c,0,x}};
    const auto& base = rgb[static_cast<int>(sector) % 6];
    return Color(std::lround((base[0] + m) * 255),
                 std::lround((base[1] + m) * 255),
                 std::lround((base[2] + m) * 255));
}

inline ColorWheelValue toColorWheel(Color color)
{
    const float r = color.r / 255.0f, g = color.g / 255.0f, b = color.b / 255.0f;
    const float max = std::max(r, std::max(g,b)), min = std::min(r, std::min(g,b));
    const float range = max - min;
    if (range == 0)
        return {0, 0, max};
    const float sector = max == r ? (g-b)/range : max == g ? (b-r)/range + 2 : (r-g)/range + 4;
    return {sector < 0 ? (sector + 6) * 60 : sector * 60, range / max, max};
}

#pragma once
#include <cstdint>

struct Rgb
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

struct BreathTheme
{
    Rgb ringIn;
    Rgb ringOut;
    Rgb trail;
    uint32_t trailMs;
};

constexpr BreathTheme cThemeAurora{{120, 255, 205}, {150, 150, 255}, {70, 60, 200}, 2000};

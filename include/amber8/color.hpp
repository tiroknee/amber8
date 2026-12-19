#pragma once
// Derived from Phosphor a2bdb4f, copyright 2026 tiroknee (MIT, see LICENSE).
#include <cstdint>
#include <initializer_list>

namespace amber8 {
using Color = std::uint32_t;
inline constexpr Color ink = 0x89ffad, background = 0x020c09;

inline Color blend(Color a, Color b, double opacity) {
    if (!(opacity > 0)) return a;
    if (opacity >= 1) return b;
    Color result = 0;
    for (int shift : {0, 8, 16}) {
        int x = (a >> shift) & 255, y = (b >> shift) & 255;
        result |= Color(x + (y - x) * opacity + .5) << shift;
    }
    return result;
}
}

#pragma once
#include "canvas.hpp"

namespace amber8 {
struct Theme {
    Color paper, text, accent, muted, track;
};
inline constexpr Theme phosphor{background, ink, ink, 0x70ba91, 0x15372b};
inline constexpr Theme amber{0x130e09, 0xffe4b3, 0xffb43e, 0xd7a76c, 0x44301d};
inline constexpr Theme ice{0x081323, 0xe1f3ff, 0x68dcff, 0x92b8d2, 0x193451};

struct Widgets {
    Surface& canvas;
    Theme theme = phosphor;

    void label(int x, int y, std::string_view title, std::uint16_t scale = 2) const {
        canvas.text(title, x, y, scale, theme.text);
    }

    // Adapted from Phosphor Screen::band, copyright 2026 tiroknee (MIT, see LICENSE).
    void button(int x, int y, int width, std::string_view title,
                bool focused, bool enabled = true) const {
        if (width <= 0) return;
        focused = focused && enabled;
        if (focused) canvas.rect(x, y, width, 26, theme.accent);
        auto color = focused ? theme.paper : enabled ? theme.text : theme.muted;
        auto visible = font::fit(title, width/2);
        canvas.text(visible, x+width/2, y+13-font::height(visible), 2, color,
                    focused ? 1 : enabled ? .9 : .55, true);
    }

    void meter(int x, int y, int width, int percent) const {
        if (width <= 0) return;
        canvas.rect(x, y, width, 10, theme.track);
        int filled = int(std::int64_t(width)*std::clamp(percent, 0, 100)/100);
        canvas.rect(x, y, filled, 10, theme.accent);
    }

    void toggle(int x, int y, bool on) const {
        canvas.rect(x, y, 40, 18, on ? theme.accent : theme.track);
        canvas.rect(x+(on ? 24 : 2), y+2, 14, 14, on ? theme.paper : theme.muted);
    }
};
}

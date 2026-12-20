#pragma once
// Drawing adapted from Phosphor a2bdb4f, copyright 2026 tiroknee (MIT, see LICENSE).
#include "color.hpp"
#include "bold.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <vector>

namespace amber8 {
class Canvas {
    using Wide = std::int64_t;
    int w_, h_;
    std::vector<Color> pixels_;

    void fill(Wide x, Wide y, int w, int h, Color c, double opacity) {
        Wide left = std::max<Wide>(0, x), right = std::min<Wide>(w_, x+w);
        if (left >= right) return;
        Wide bottom = std::min<Wide>(h_, y+h);
        for (Wide row = std::max<Wide>(0, y); row < bottom; ++row) {
            auto p = pixels_.data() + row*w_ + left;
            if (opacity >= 1) std::fill_n(p, right-left, c);
            else for (Wide i = 0; i < right-left; ++i) p[i] = blend(p[i], c, opacity);
        }
    }
public:
    explicit Canvas(std::uint16_t width = 640, std::uint16_t height = 360)
        : w_(width), h_(height), pixels_(std::size_t(width)*height, background) {}
    int width() const { return w_; }
    int height() const { return h_; }
    Color* data() { return pixels_.data(); }
    const Color* data() const { return pixels_.data(); }
    void clear(Color c = background) { std::fill(pixels_.begin(), pixels_.end(), c); }
    void pixel(int x, int y, Color c = ink, double opacity = 1) {
        fill(x, y, 1, 1, c, opacity);
    }
    void rect(int x, int y, int w, int h, Color c = ink, double opacity = 1) {
        fill(x, y, w, h, c, opacity);
    }

    // Clip along the dominant axis without changing Phosphor's division rounding.
    void line(int x, int y, int endX, int endY, Color c = ink, int weight = 1) {
        if (weight <= 0) return;
        Wide dx = Wide(endX)-x, dy = Wide(endY)-y;
        Wide ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        bool horizontal = ax >= ay;
        Wide start = horizontal ? x : y, limit = horizontal ? w_ : h_;
        bool forward = (horizontal ? dx : dy) >= 0;
        Wide first = forward ? 1-weight-start : start-limit+1;
        Wide last = forward ? limit-1-start : start+weight-1;
        Wide n = std::max(ax, ay);
        if (!n) return rect(x, y, weight, weight, c);
        for (Wide i = std::max<Wide>(0, first); i <= std::min(n, last); ++i) {
            Wide u = std::uint64_t(ax)*i/n, v = std::uint64_t(ay)*i/n;
            fill(x + (dx < 0 ? -u : u), y + (dy < 0 ? -v : v), weight, weight, c, 1);
        }
    }

    void text(std::string_view label, int x, int y, std::uint16_t scale = 1,
              Color c = ink, double opacity = 1, bool center = false,
              std::uint16_t spacing = 1) {
        text(label,x,y,scale,font::Weight::Regular,c,opacity,center,spacing);
    }

    void text(std::string_view label, int x, int y, std::uint16_t scale,
              font::Weight weight, Color c = ink, double opacity = 1,
              bool center = false, std::uint16_t spacing = 1) {
        if (!scale || label.empty()) return;
        Wide step = (5 + Wide(spacing))*scale;
        Wide pen = x;
        if (center) pen -= (font::width(label,spacing)*scale)/2;
        const bool bold = weight == font::Weight::Bold;
        const auto shades = bold ? ramp(c) : Ramp{};
        auto paint = [&](int dx,int dy,int w,int h,int shade) {
            fill(pen+dx,Wide(y)+dy,w,h,shades[shade],opacity);
        };
        while (!label.empty()) {
            auto code = font::decode(label);
            if (font::selector(code)) continue;
            if (code >= 128) {
                if (auto symbol = font::lookup(code)) {
                    if (bold && symbol->width==5 && symbol->height<=8) {
                        font::detail::Letter g;
                        std::copy_n(font::rows+symbol->offset,symbol->height,g.rows);
                        font::detail::bold(g,0,scale,spacing!=0,paint);
                    } else for (int r=0; r<symbol->height; ++r) {
                        auto row=font::rows[symbol->offset+r];
                        for (int b=0; b<symbol->width; ++b)
                            if (row & (1 << (symbol->width-b-1)))
                                fill(pen+b*scale, Wide(y)+r*scale, scale, scale, c, opacity);
                    }
                    pen += Wide(font::advance(symbol,spacing))*scale;
                    continue;
                }
            }
            char ch = code>=32 && code<=126 ? char(code) : '?';
            if (pen >= w_) break;
            auto index = font::chars.find(ch);
            if (index != std::string_view::npos) {
                auto bits = font::glyph[index];
                int drop = std::string_view("gjpqy,;").find(ch) != std::string_view::npos;
                if (bold) {
                    font::detail::Letter g;
                    for (int r=0;r<7;++r) g.rows[r+drop]=std::uint8_t(bits>>((6-r)*8));
                    font::detail::bold(g,ch,scale,spacing!=0,paint);
                } else for (int r = 0; r < 7; ++r)
                    for (int b = 0; b < 5; ++b)
                        if ((bits >> ((6-r)*8+4-b)) & 1)
                            fill(pen+b*scale, Wide(y)+(r+drop)*scale, scale, scale, c, opacity);
            }
            pen += step;
        }
    }
};
}

#pragma once
// Drawing adapted from Phosphor a2bdb4f, copyright 2026 tiroknee (MIT, see LICENSE).
#include "color.hpp"
#include "style.hpp"
#include "invalidation.hpp"
#include "bold.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <vector>

namespace amber8 {
class CanvasView;

// Canvas and its non-owning views share this drawing interface.
class Surface {
    friend class Canvas;
    friend class CanvasView;
    template<unsigned, unsigned, unsigned, bool> friend struct Sprite;
    using Wide = std::int64_t;
    struct Frame {
        Color* pixels;
        Rect bounds;
        DirtyRegions repaint, pending;
    };
    Frame* frame_;
    int w_, h_;
    Wide ox_, oy_;
    Rect clip_; // Absolute framebuffer coordinates, including ancestor clipping.

    Surface(Frame* frame, Rect clip, Wide x, Wide y, int w, int h)
        : frame_(frame), w_(w), h_(h), ox_(x), oy_(y), clip_(clip) {}
    Surface(const Surface&) = default;
    Surface& operator=(const Surface&) = default;

    Rect clipped(Wide x, Wide y, int w, int h) const {
        x += ox_;
        y += oy_;
        Wide left = std::max<Wide>(clip_.x, x);
        Wide right = std::min<Wide>(clip_.x + clip_.width, x+w);
        Wide top = std::max<Wide>(clip_.y, y);
        Wide bottom = std::min<Wide>(clip_.y + clip_.height, y+h);
        if (left >= right || top >= bottom) return {};
        return {int(left), int(top), int(right-left), int(bottom-top)};
    }

    // Complex primitives accumulate one visible bound instead of one region per pixel.
    void record(Rect r) { frame_->pending.add(r, frame_->bounds); }

    void fill(Wide x, Wide y, int w, int h, Color c, double opacity, Rect* batch = nullptr) {
        auto r = clipped(x, y, w, h);
        if (!r.width || !(opacity > 0)) return;
        if (!frame_->pending.full()) {
            if (batch) *batch = detail::enclosing(*batch, r);
            else record(r);
        }
        const auto stride = frame_->bounds.width;
        auto start = frame_->pixels + std::size_t(r.y)*stride + r.x;
        if (opacity >= 1 && r.width == stride) {
            std::fill_n(start, std::size_t(stride)*r.height, c);
            return;
        }
        for (int row = 0; row < r.height; ++row) {
            auto p = start + std::size_t(row)*stride;
            if (opacity >= 1) std::fill_n(p, r.width, c);
            else for (int i = 0; i < r.width; ++i) p[i] = blend(p[i], c, opacity);
        }
    }
protected:
    ~Surface() = default;
public:
    int width() const { return w_; }
    int height() const { return h_; }
    Rect bounds() const { return {0, 0, w_, h_}; }
    CanvasView region(Rect area);
    void invalidate() { invalidate(bounds()); }
    void invalidate(Rect area) {
        if (area.empty()) return;
        auto r = clipped(area.x, area.y, area.width, area.height);
        frame_->repaint.add(r, frame_->bounds);
        frame_->pending.add(r, frame_->bounds);
    }
    void clear(Color c = background) { fill(0, 0, w_, h_, c, 1); }
    void pixel(Point p, Color c = ink, Opacity opacity = Opacity{1}) {
        fill(p.x, p.y, 1, 1, c, opacity.value());
    }
    void rect(Rect bounds, Color c = ink, Opacity opacity = Opacity{1}) {
        if (!bounds.empty())
            fill(bounds.x, bounds.y, bounds.width, bounds.height, c, opacity.value());
    }
    void line(Point from, Point to, Color c = ink, StrokeWidth width = StrokeWidth{1}) {
        line(from.x, from.y, to.x, to.y, c, width.value());
    }
    void text(std::string_view label, Point at) {
        text(label, at.x, at.y);
    }

    void pixel(int x, int y, Color c = ink, double opacity = 1) {
        fill(x, y, 1, 1, c, opacity);
    }
    void rect(int x, int y, int w, int h, Color c = ink, double opacity = 1) {
        fill(x, y, w, h, c, opacity);
    }

    // Clip along the dominant axis without changing Phosphor's division rounding.
    void line(int x, int y, int endX, int endY, Color c = ink, int weight = 1) {
        if (weight <= 0 || !clip_.width) return;
        Wide dx = Wide(endX)-x, dy = Wide(endY)-y;
        Wide ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        bool horizontal = ax >= ay;
        Wide start = horizontal ? Wide(x)+ox_-clip_.x : Wide(y)+oy_-clip_.y;
        Wide limit = horizontal ? clip_.width : clip_.height;
        bool forward = (horizontal ? dx : dy) >= 0;
        Wide first = forward ? 1-weight-start : start-limit+1;
        Wide last = forward ? limit-1-start : start+weight-1;
        Wide n = std::max(ax, ay);
        if (!n) return rect(x, y, weight, weight, c);
        Rect batch{};
        for (Wide i = std::max<Wide>(0, first); i <= std::min(n, last); ++i) {
            Wide u = std::uint64_t(ax)*i/n, v = std::uint64_t(ay)*i/n;
            fill(x + (dx < 0 ? -u : u), y + (dy < 0 ? -v : v), weight, weight, c, 1, &batch);
        }
        record(batch);
    }

    void text(std::string_view label, int x, int y, std::uint16_t scale = 1,
              Color c = ink, double opacity = 1, bool center = false,
              std::uint16_t spacing = 1) {
        text(label,x,y,scale,font::Weight::Regular,c,opacity,center,spacing);
    }

    void text(std::string_view label, int x, int y, std::uint16_t scale,
              font::Weight weight, Color c = ink, double opacity = 1,
              bool center = false, std::uint16_t spacing = 1) {
        if (!scale || label.empty() || !clip_.width) return;
        Rect batch{};
        Wide step = (5 + Wide(spacing))*scale;
        Wide pen = x;
        if (center) pen -= (font::width(label,spacing)*scale)/2;
        const bool bold = weight == font::Weight::Bold;
        const auto shades = bold ? ramp(c) : Ramp{};
        auto paint = [&](int dx,int dy,int w,int h,int shade) {
            fill(pen+dx,Wide(y)+dy,w,h,shades[shade],opacity,&batch);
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
                                fill(pen+b*scale, Wide(y)+r*scale, scale, scale, c, opacity, &batch);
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
                } else for (int r = 0; r < 7; ++r) {
                    // Clip and track one horizontal run at a time.
                    unsigned row = (bits >> ((6-r)*8)) & 31;
                    for (int b = 0; b < 5;) {
                        if (!(row & (16 >> b))) { ++b; continue; }
                        int first = b++;
                        while (b < 5 && (row & (16 >> b))) ++b;
                        fill(pen+first*scale, Wide(y)+(r+drop)*scale,
                             (b-first)*scale, scale, c, opacity, &batch);
                    }
                }
            }
            pen += step;
        }
        record(batch);
    }
};

class CanvasView : public Surface {
    friend class Surface;
    using Surface::Surface;
};

inline CanvasView Surface::region(Rect area) {
    if (area.empty() || !clip_.width)
        return {frame_, {}, 0, 0, std::max(0, area.width), std::max(0, area.height)};
    return {frame_, clipped(area.x, area.y, area.width, area.height),
            ox_+area.x, oy_+area.y, area.width, area.height};
}

class Canvas : public Surface {
    std::vector<Color> pixels_;
    Frame storage_;

    void bind(int w, int h) {
        storage_.pixels = pixels_.data();
        storage_.bounds = {0, 0, w, h};
        static_cast<Surface&>(*this) = Surface(&storage_, storage_.bounds, 0, 0, w, h);
    }
public:
    explicit Canvas(std::uint16_t width = 640, std::uint16_t height = 360)
        : Surface(nullptr, {}, 0, 0, 0, 0), pixels_(std::size_t(width)*height, background) {
        bind(width, height);
        invalidate();
    }
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;
    Canvas(Canvas&& other) noexcept : Canvas(0, 0) { *this = std::move(other); }
    Canvas& operator=(Canvas&& other) noexcept {
        if (this != &other) {
            pixels_ = std::move(other.pixels_);
            storage_ = std::exchange(other.storage_, Frame{});
            bind(other.width(), other.height());
            other.bind(0, 0);
        }
        return *this;
    }
    Canvas clone() const {
        Canvas copy(width(), height());
        std::copy(pixels_.begin(), pixels_.end(), copy.pixels_.begin());
        return copy;
    }
    Color* data() { return pixels_.data(); }
    const Color* data() const { return pixels_.data(); }
    bool needsRepaint() const { return !storage_.repaint.empty(); }
    DirtyRegions consumeRepaint() { return std::exchange(storage_.repaint, {}); }
    const DirtyRegions& pending() const { return storage_.pending; }

    // Commit only the submitted batch. Writes during the callback remain pending.
    template<class Present>
    bool present(Present&& submit) {
        if (pending().empty()) return true;
        auto batch = std::exchange(storage_.pending, {});
        struct Retry {
            Canvas& canvas;
            const DirtyRegions& batch;
            bool success = false;
            ~Retry() {
                if (!success)
                    for (auto r : batch) canvas.storage_.pending.add(r, canvas.bounds());
            }
        } retry{*this, batch};
        retry.success = submit(static_cast<const Color*>(data()), std::as_const(batch));
        return retry.success;
    }
};
}

#pragma once
#include "color.hpp"
#include "result.hpp"
#include <memory>
#include <string_view>

namespace amber8 {
class Surface;
struct TextStyle;
class TextLayout;

namespace font {
bool warmup();
enum class Face { Pixel, Symbols, Terminal, Next400, Next450, Next650, Mono520, Mono700 };
struct Metrics {
    int ascent, descent, height, lineSkip;
    bool monospace;
};

namespace detail {
struct FaceData;
struct LayoutData;
// Native Pixel and Symbol coverage, populated once from TrueType outlines.
struct Cell { std::uint16_t rows[12]{}; };
const Cell& cell(char32_t code);
}

// Immutable size and fallback chain. Keep on the creating thread.
class Font {
    std::shared_ptr<detail::FaceData> data_;
    explicit Font(std::shared_ptr<detail::FaceData> data) : data_(std::move(data)) {}
    friend class amber8::TextLayout;
    static Result<Font> load(const void*, std::size_t, int, bool, bool, const Font*);
public:
    static Result<Font> open(Face face, int pixels, const Font* fallback=nullptr);
    // Copies the input. No borrowed memory or file handles.
    static Result<Font> fromBytes(const void* bytes, std::size_t length, int pixels,
                                  const Font* fallback=nullptr);
    Metrics metrics() const;
    bool contains(char32_t code) const;
    std::string_view fit(std::string_view text, int width) const;
};
} // namespace font

struct TextRun {
    std::string_view text;
    const font::Font& font;
    Color color;
};

// Prepared text owns its coverage and UTF-8 byte positions. Repainting does
// not call a shaper, access the source string or allocate a new surface.
class TextLayout {
    std::shared_ptr<font::detail::LayoutData> data_;
    explicit TextLayout(std::shared_ptr<font::detail::LayoutData> data) : data_(std::move(data)) {}
public:
    static Result<TextLayout> prepare(std::string_view text, const TextStyle& style,
                                      Size bounds={INT32_MAX,INT32_MAX});
    static Size measure(std::string_view, const TextStyle&, Size);
    static Result<TextLayout> compose(const TextRun* runs, std::size_t count);
    Size size() const;
    int baseline() const;
    Point caret(std::size_t byteOffset) const;
    std::size_t hitTest(Point point) const;
    void draw(Surface&, Point topLeft, Opacity opacity=Opacity{1}) const;
    void draw(Surface&, Point topLeft, Color ink, Opacity opacity=Opacity{1}) const;
private:
    void paint(Surface&, Point, const Color*, Opacity) const;
    static Result<TextLayout> build(std::string_view, const TextStyle&, Size, bool);
};
}

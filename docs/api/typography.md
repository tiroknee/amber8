# Typography and text layout

Use `<amber8/amber8.hpp>` for drawing or `<amber8/typography.hpp>` for measurement alone. The same `TextStyle` controls both. The default compatibility grid uses no heap storage after warm-up. Explicit fonts use a preparation step.

## Sized faces and reusable labels

The [runtime](../USING-AMBER8.md) uses SDL3_ttf for all font rasterization. No window or video initialization is needed. The default style uses cached coverage from the Pixel and Symbols outlines, preserving the original integer grid. Call `font::warmup()` once and check its boolean result before a timed loop. The first use otherwise initializes the grid lazily. For explicit sizes, open a face once on the drawing thread.

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen{320,180};
    auto next=font::Font::open(font::Face::Next450,21);
    auto mono=font::Font::open(font::Face::Mono520,19);
    if (!next || !mono) return 1;

    TextStyle body;
    body.font=&next.value();
    body.wrap=TextWrap::Word;
    body.lineSpacing=LineSpacing{1};
    body.color=Color{0xffdfa4};
    auto label=TextLayout::prepare("Meet at the north gate after sunset.",body,{288,90});
    if (!label) return 2;
    label.value().draw(screen,{16,12});

    TextRun runs[]={{"Channel  ",next.value(),body.color},
                    {"146.520 MHz",mono.value(),Color{0xffbb44}}};
    auto channel=TextLayout::compose(runs,2);
    if (!channel) return 3;
    channel.value().draw(screen,{16,112});
    return 0;
}
```

- `font::Face` includes Pixel, Symbols, Terminal (ANAKRON), Next400, Next450, Next650, Mono520 and Mono700. A face sets both weight and pixel size. Request 1 through 1024 logical pixels. For crisp integer grids use multiples of 8 for Pixel or 12 for Terminal. The compatibility style's scale, spacing and bold filter apply only when `style.font` is null.
- `font::Font::open(face,pixels)` returns a checked result. `font::Font::fromBytes(pointer,byteCount,pixels)` copies application font data. Both support a final pointer to a fallback font. A supplied fallback replaces the default Symbols fallback and retains its own chain. Keep the style's borrowed font alive at the same address. Use and destroy font handles on their creating thread. Copies share the same resources. Prepared layouts have independent lifetimes.
- `face.metrics()` reports ascent, signed descent, height, line skip and fixed-width status. `face.contains(code)` includes fallbacks. Unsupported input displays a question mark in the bundled text faces. Malformed UTF-8 consumes invalid sequences safely. The repertoire depends on the selected faces. Complete bidi editing and grapheme navigation remain outside the 1.0 contract.
- `Canvas::text`, `font::measure` and `font::fit` accept a style with a borrowed face. Explicit faces use native kerning and advances. Wrapping uses SDL3_ttf line breaks for words and UTF-8 boundaries for character wrapping. Ellipsis uses three periods. Set `sixteenTones` to quantize coverage to 16 levels. Full opacity over flat paper yields the intended 16-tone ramp.
- `TextLayout::prepare` requires a sized face. Creation and shaping can allocate, including when using the convenience drawing calls. A single rasterized line is limited to 16,777,216 pixels. Check the result before using it. Reuse the layout until the text, face, wrapping, alignment, spacing or bounds change. Its `draw` overloads accept a top-left point and optional opacity, or a replacement color and opacity. Repainting a prepared layout does not allocate. The opacity argument controls prepared drawing independently of the source style.
- `layout.baseline()` is measured down from the top. `layout.caret(byteOffset)` gives a local point. `layout.hitTest(point)` returns a UTF-8 byte boundary. `compose` joins colored runs on one baseline. The caller chooses breaks between mixed runs. For multiline paragraphs use a single face per prepared block.
- Widget styles borrow the same face through `WidgetStyle::font`. A local style copy changes one widget. `TextInputOptions::font` overrides the widget font. Use explicit row heights large enough for the selected metrics. Fields shape the entire value, including kerning, before painting selections.

## A heading and a bounded message

```cpp
#include <amber8/amber8.hpp>

int main() {
    using namespace amber8;
    Canvas screen;
    TextStyle heading;
    heading.scale = Scale{3};
    heading.weight = font::Weight::Bold;
    heading.color = Color{0xffb43e};
    heading.horizontal = HorizontalAlign::Center;
    screen.text("North relay", Point{320, 16}, heading);

    TextStyle body;
    body.scale = Scale{2};
    body.wrap = TextWrap::Word;
    body.lineSpacing = LineSpacing{3};
    body.overflow = TextOverflow::Ellipsis;

    Rect box{24, 60, 220, 54};
    auto message = u8"Meet at the café by the ferry terminal.\nBring a radio.";
    Size used = font::measure(message, box.size(), body);
    screen.text(message, box, body);
    return used.height > 0 && used.height <= box.height ? 0 : 1;
}
```

## Placement

`screen.text(label, Point{x,y}, style)` anchors the text at a point. Right and bottom anchor the exclusive edges. Center and middle round the starting coordinate down, including negative coordinates. For example, an 11-pixel label centered at x = 20 starts at x = 14. Hard line breaks work without a box.

`screen.text(label, Rect{x,y,w,h}, style)` lays out a block within a clipped region. Alignment places each line horizontally and the whole block vertically. Nested views retain their ancestor clips. Supply an explicit `Point` or `Rect` when using braces. Omitting the style selects the defaults.

| Field | Default | Meaning |
|---|---|---|
| `font` | `nullptr` | Borrow a sized font or use the compatibility grid |
| `sixteenTones` | `false` | Quantize explicit face coverage |
| `scale` | `Scale{1}` | Integer pixel magnification |
| `color` | `Color{0xffffff}` | RGB text color |
| `weight` | `font::Weight::Regular` | Regular or Bold |
| `opacity` | `Opacity{1}` | Coverage from 0 to 1 |
| `spacing` | `Spacing{1}` | Unscaled columns between glyphs. Six-column terminal cells stay contiguous. |
| `lineSpacing` | `LineSpacing{0}` | Extra output pixels between lines |
| `horizontal` | `HorizontalAlign::Left` | Left, Center, Right |
| `vertical` | `VerticalAlign::Top` | Top, Middle, Bottom |
| `wrap` | `TextWrap::None` | None, Word, Character |
| `overflow` | `TextOverflow::Clip` | Clip or Ellipsis |

## Measurement and fitting

- `font::measure(label, style)` returns a `Size` in scaled pixels for the text with explicit line breaks. `font::width` and `font::height` return its components. The empty string measures zero. A blank line reserves seven scaled rows.
- `font::measure(label, bounds, style)` takes a `Size` and uses the same wrapping, truncation and clipping constraints as drawing. Use the actual box for placement. The result describes the space occupied by the lines, excluding alignment offsets.
- `font::fit(label, available, style)` returns a borrowed `std::string_view` of the longest first-line prefix fitting the pixel budget. Keep the original string alive. Fitting stops at a line break and never splits a valid UTF-8 code point.
- Measurement includes glyph cells, descenders and visible Bold expansion. The last ordinary spacing gap is excluded. At default settings `AB` measures 11 pixels and fits in 11. A scale of 2 doubles the regular width to 22.

On the compatibility grid, word wrapping breaks at ASCII spaces, discards separator spaces at a soft break and falls back to code points for long words. Character wrapping uses code points. A single oversized glyph is clipped. LF, CR and CRLF are explicit breaks. Clipping permits a partial last line. Ellipsis reserves three ASCII periods on a truncated line or the final line when the next line cannot fit. If the periods alone exceed the available width, the truncated line draws nothing.

## Migration

Replace positional text calls with a location and a reusable style. For example, replace `screen.text("AB", 20, 10, 2, ink)` with `screen.text("AB", Point{20,10}, TextStyle{Scale{2},ink})`. Set alignment by name. Pass the same style to fitting and drawing without manually dividing the available width by the scale.

The built-in typeface, glyph coverage and fallback behavior are described in the [library guide](../API.md#extended-character-set).

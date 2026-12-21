# Amber8 library guide

Start with `<amber8/amber8.hpp>` for portable drawing or include individual headers. See [geometry, styling, results and versioning](api/geometry.md) and [Canvas ownership, views and partial updates](api/canvas.md). The positional calls below remain available during migration.

## Standalone core

Copy include/amber8 with its MIT license into your include path. The default canvas owns one contiguous 921,600-byte framebuffer of 0x00RRGGBB words. Pass unsigned 16-bit width and height to change dimensions. All drawing clips to canvas bounds. Coordinates are integers, rectangles are filled and lines include both endpoints. Amber8 Font is the built-in 5×7 bitmap typeface derived from Phosphor. Its digit 8 also supplies the showroom mark. It supports all 95 printable ASCII characters. The Phosphor uppercase and digits are unchanged. Amber8 uses a true tilde in place of the original degree placeholder. Allow eight rows per line at 1× for the 5×7 glyphs plus descenders. Extended UTF-8 support is described below. Scale and spacing are unsigned, spacing is in unscaled columns.

```cpp
#include <amber8/canvas.hpp>
#include <amber8/invalidation.hpp>

amber8::Canvas screen;
amber8::Invalidation dirty;

void paint() {
    if (!dirty.consume()) return;
    screen.clear();
    screen.rect(12, 12, 180, 32, amber8::ink, 0.25);
    screen.text("RNET", 20, 18, 3);
    screen.line(12, 46, 191, 46);
    // Present screen.data() here.
}
```

Call dirty.invalidate() on state changes from the same thread. The first paint is pending automatically. Build the standalone example with `make build/native/frame` and run `./build/native/frame > build/native/rnet.ppm`. Only the tests and Phosphor benchmarks need the reference snapshot.

## Widget API

Include `<amber8/menu.hpp>`. Construct `amber8::Widgets ui{canvas, amber8::amber}` for label, button, meter and toggle drawing. Palettes are values with paper, text, accent, muted and track colors. Choose phosphor (default), amber, ice or supply five RGB words. Clear to the theme paper before each complete repaint.

```cpp
using namespace amber8;
Menu<3> menu{std::array<Item,3>{{{"TUNE"}, {"SCAN", false}, {"SETTINGS"}}}};
auto action = menu.press(Key::down); // skips SCAN
menu.list(ui, 24, 80, 180, 2);       // keep focus in a two-row window
```

Menu copies the items and borrows their title strings. Keep those strings alive. selected() returns a zero-based index or N if no item is enabled. Use row() for horizontal commands or list() for vertical menus. The host handles Action::activate and Action::back. Invalidate on Action::moved and visible model changes. See examples/radio/receiver.hpp for the complete loop.

Tests compare all four 640×26 Phosphor command strips on identical backgrounds, exercise navigation and palette changes, and include the receiver in the allocation counter. The receiver benchmark (build/benchmarks/widgets.json) advances focus and paints a full 640×360 frame per sample using the same timing method as the core tests. It excludes Tk and stream output. Its workload differs from the full Phosphor scene.

## Indexed pixel art
See [MeshCore sizing and RNET bitmap v1](../examples/radio/MESHCORE.md) for the proposed on-air format and its offline tests.

Open #art for a portable radio, mountain lake and icons rendered at three depths. Click or drag across the 16×16 sprite editor. Choose Erase or use the right mouse button for transparency. The fourth icon updates in every column. Choose the export depth to save a transparent sprite PNG in the current theme or a reusable C++17 header. Save PNG above the display exports the whole comparison. The editor holds changes in memory until reload.

```cpp
#include "sprite.hpp" // downloaded header defining mySprite
#include <amber8/widgets.hpp>

void paintSprite(amber8::Canvas& canvas) {
    constexpr auto shades = amber8::ramp(amber8::amber.accent);
    mySprite.draw(canvas, 12, 12, shades, 3);
}
```

The library header is amber8/sprite.hpp. Sprite<W,H,Bits,Masked> holds a fixed array of packed indices. Pixel i = y*W+x begins at bit i*Bits, least significant bit first. Rows have no padding. A mask, if present, starts at the next whole byte after the color plane and uses one bit per pixel in the same order. One means opaque. Index zero is true black. at(x,y) returns -1 for a transparent or out-of-bounds pixel.

- One bit uses shades 0 and 7. Two bits map RNET values 0–3 to 0, 2, 5 and 7. Three bits use all eight.
- The ramp rounds each RGB channel times the index divided by seven to the nearest integer. The theme accent supplies the full color. Precompute once per theme change. Text and the existing 32-bit framebuffer are unchanged.
- A masked 16×16 sprite occupies 64, 96 or 128 bytes at the three depths. An unmasked 640×360 three-bit image takes 86,400 bytes.
- Run python3 tools/generators/art.py to regenerate the original demo assets. make test-browser compiles the downloaded star headers and compares their bytes with the generated examples. Run make test-web for native and WASM comparison in all three themes.

## Extended character set

Open #symbols to browse 165 additional glyphs. Filter by category, name, pasted character or Unicode code point. Select a tile to copy the Unicode text. If clipboard access is unavailable, copy from the selected field. Paste into Bitmap text to try a mixed line. Save PNG exports the complete 640×360 atlas in the selected palette. Other apps use their own fonts for pasted text.

Amber8 Font has 260 glyphs including 95 printable ASCII characters, 12 faces, 4 reactions, 8 device icons, 36 terminal glyphs, 42 general symbols and 63 accented or extended Latin letters. Custom 16×16 icons are separate sprites and have no font code points. Use UTF-8 source files with C++17.

```cpp
screen.text(u8"📻 Café 21°C  © 2026", 12, 12, 2);
screen.text(u8"┌───────┐", 12, 44, 2);
screen.text(u8"│ RNET  │", 12, 60, 2);
screen.text(u8"└───────┘", 12, 76, 2);
```

Regular is the default. Pass a weight after the scale to select it explicitly.

```cpp
using amber8::font::Weight;
screen.text("North relay", 12, 12, 3, Weight::Regular);
screen.text("North relay", 12, 44, 3, Weight::Bold, amber8::amber.accent);
```

Bold uses the eight-shade ink ramp for ASCII and extended Latin. Icons and terminal graphics retain their original pixels. At 1×, shaded strokes include hand-tuned edges for `MWm8@0Be`. Larger sizes expand strokes by 35% horizontally and 26.25% vertically, using the available spacing. Both weights share advances and centering. Reserve the full cell for drawing or clearing Bold, including the trailing spacing and eighth row. With zero spacing the right edge stops at the glyph boundary.

Measure in unscaled pixels with amber8::font::width(label) and height(label). Use fit(label, available) to trim at UTF-8 boundaries with default spacing. Glyphs align at the top. Allow 12 rows for mixed lines with faces, 8 for standard text and icons. Terminal blocks and lines use contiguous 6×8 cells. Glyphs inherit the text color and opacity.

The decoder supports a fixed repertoire of individual code points and skips text and emoji presentation selectors. Unknown characters and malformed sequences use a question mark. Complex emoji sequences, skin tones, flag pairs and combining marks have no shaping support. Use precomposed letters in native code. The browser sample normalizes to NFC.

Edit tools/generators/symbols.py and run `python3 tools/generators/symbols.py` to regenerate the checked-in C++ tables and search metadata. Rebuild and run native, WASM and browser checks after changes. The reference renderer and snapshots stay frozen.

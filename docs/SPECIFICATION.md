# Amber8 1.0 specification

**Implemented baseline · 1.0.0-rc.5**

**RC4 contract · [Consolidated API review](RC4-API.md)**

D68–D93 extend this specification for RC4. The final review approved the target declarations. The [M7 review](RC4-VALIDATION.md) records implementation evidence. Display and SDL3 input translation graduated together under D74.

This describes the intended release. Use the [current API guide](API.md) for code that builds today. The [decision record](DECISIONS.md) explains the scope. Decisions D38–D59 are incorporated below. The contracts describe required behavior for 1.0.

## 1. Public surface and ownership · D01–D10, D20, D35, D38–D40, D57

Amber8 is an independent C++17 library. D94–D100 require the compiled SDL3_ttf text runtime after RC4. Support individual headers and a recommended `<amber8/amber8.hpp>` for the stable portable surface. Keep experimental APIs and host dependencies out of the default include. Effects are opt-in through `<amber8/effects.hpp>`.

| Surface | Commitment |
|---|---|
| Stable for 1.x | Geometry, colors, drawing, views, text, sprite assets, widget styling, controls, input events, layout, invalidation and animation timing. Include the public result and version types. |
| Supported optional SDL3 package | Display, automatic Canvas presentation and input translation have 1.x source compatibility. |
| Experimental | Adaptive rate control, pixel editor, display effects including their Display overload, and event waiting. Interfaces can change independently. |
| Internal | Glyph tables, storage offsets, UTF-8 decoder helpers, stroke algorithms and implementation helpers. |
| Host or application | Device events, clocks, clipboard, file access, browser bindings, routing, focus, application data, transport and persistence. The showroom demonstrates integration. |

Use `Point` for coordinates, `Size` for dimensions and `Rect` for positioned bounds. Use public mutable signed 32-bit fields and validate dimensions when consumed. Provide geometry helpers such as `center()`, `inset()` and `movedBy()`.

Distinguish scale, spacing, weight, opacity, alignment and RGB color at compile time. Swapping unrelated typed arguments must fail to compile. Preserve a simple default text call using a point. Replace loose positional styling before 1.0 and migrate all in-tree consumers including benchmarks.

Canvas owns its contiguous row-major RGB framebuffer. Default dimensions are 640×360, or 921,600 bytes at four bytes per pixel. Expose dimensions and borrowed mutable and const pixel access. Canvas supports moves and prohibits implicit copying. Use `clone()` to allocate an independent copy explicitly. A `CanvasView` is freely copyable. Destruction, replacement or ownership transfer invalidates every view of the affected storage, including nested views and copies. Recreate views and reacquire pixel pointers from the current owner. Views, input buffers, list providers, labels and sprite data must remain valid for their use. Keep the owner alive while any view is in use.

Resource creation, explicit-face shaping, measurement and immediate drawing may allocate. Prepared label repaint, compatibility text after warm-up, primitive drawing, clipping, dirty tracking, transformations and result handling must operate without heap allocation after setup. Allocate optional working storage only when that feature is used. Supply time, events and seeds explicitly. Sequence random draws.

| Situation | Required behavior |
|---|---|
| Invalid drawing value | Reject invalid constant expressions where possible. Assert for invalid runtime values in debug. Clamp or ignore safely in release. Signed offscreen positions remain valid. |
| Malformed external data or insufficient output capacity | Return a typed error through allocation-free `[[nodiscard]] Result<T>`. Check success before accessing the value. Never assert on malformed input. |
| Recoverable error categories | Distinguish invalid format, unsupported version, invalid dimensions, incomplete data and insufficient buffer space. |

### Validation ranges

Validate styling inputs before narrowing to compact storage. Apply D09 at construction for typed values and at consumption for mutable geometry. The release behavior below concerns drawing calls. Asset parsing and external data validation still return typed errors.

| Value | Valid range | Release behavior |
|---|---|---|
| `Opacity` | 0.0–1.0 | Clamp |
| `Scale`, `StrokeWidth` | 1–255 | Clamp |
| `Spacing`, `LineSpacing` | 0–255 | Clamp |
| Widget dimensions, padding and gaps | Positive dimensions, nonnegative padding and gaps | Clamp to minimum, saturate derived extents |
| `CornerRadius` | 0 through half the shorter side, rounded down | Clamp to the shape |
| `Point`, `Rect` origin | Signed 32-bit coordinates | Clip drawing to visible bounds |
| `Size`, `Rect` dimensions | Nonnegative signed 32-bit values | Ignore operations with negative dimensions |

A zero width or height is valid and draws nothing. Calculate clipping and bounds without overflowing at signed coordinate limits.

## 2. Canvas, views and updates · D13–D16, D18–D20, D41–D43, D62

Support clear, pixel, line, filled rectangle, outline, circle, ellipse, triangle and rounded rectangle. Provide filled and outlined forms of closed shapes. Preserve inclusive line endpoints and clipping. Clip even when geometry begins offscreen. Ensure calculations cannot overflow into an out-of-bounds write.

`Canvas::region(Rect)` returns a lightweight `CanvasView`. The requested origin becomes local (0, 0). Nested drawing is clipped to the intersection of all ancestor bounds and the framebuffer. Drawing operations share the same pixels and use local coordinates. Empty intersections draw nothing. No child framebuffer is created.

Use `Color` for 0x00RRGGBB. A new canvas and parameterless clear use black. Drawing and text default to white. Keep `ramp` and `blend` as color utilities. D66 adds `toneRamp(background,ink)`, a 16-entry inclusive palette with integer-rounded channels. New themed application UI should use 16 tones by default; existing RGB core, opacity, legacy assets and explicitly opted-in effects are not globally quantized. The showroom includes a neutral white-to-black E Ink theme for testing. A physical panel or driver may support fewer levels or slower refresh; preview does not imply hardware validation. Applications must not rely on hue alone for meaning. Each Widgets group copies a WidgetStyle with background, foreground, accent, muted and track colors. Pass it through nested controls. Applications own theme choices, persistence and repaint scheduling. Apply standard opacity to primitives, text, sprites and widgets. Opacity zero leaves the destination unchanged and one paints the source at full coverage. Preserve sprite mask transparency.

### Blitting · D61

Copy a source rectangle to a destination point at 1:1 scale. Accept a Canvas or CanvasView, a validated read-only strided PixelView of 0x00RRGGBB words, or an RGB Sprite or SpriteView. Clip against both visible areas and preserve pixel correspondence. Support overlaps between surfaces sharing one framebuffer. External pixel and sprite data must be disjoint from destination storage. Respect mask bits in the original sprite coordinates. Record one enclosing bound for pixels written, without requesting a repaint. Empty or transparent copies do nothing. No allocation or change to D40 ownership.

### Repainting and presentation

1. The first frame requires painting. Application changes can invalidate the entire canvas, a rectangle or a view. Applications invalidate affected areas after changing styles. Canvas never schedules a repaint for a style change.
2. Applications redraw affected content immediately when servicing a repaint. Drawing records affected bounds in framebuffer coordinates after clipping. Direct pixel writes require explicit invalidation of the affected region.
3. Merge overlapping regions in fixed-capacity storage. Fall back to a full update when necessary. Hosts may upload only affected regions or use a full upload.
4. Keep repaint requests distinct from upload tracking so painting does not itself schedule endless repaints. A clean idle frame requires no drawing or upload.
5. Retain dirty regions through upload and clear the submitted regions only after successful presentation. If upload or presentation fails, retry with the pending regions and any newly affected bounds.

## 3. Typography · D02, D03, D07, D11, D12, D43–D46, D67

D94–D100 supersede D67’s offline atlas plan. Screen drawing uses SDL3_ttf with native Pixel and Symbol coverage cached for compatible integer drawing and bold. Preserve existing spacing, clipping, UTF-8 fallback and placement. Explicit faces have runtime pixel sizes, native advances, configurable fallback and an optional sixteen-tone mode. Face creation and shaping may allocate. Retained layout repaint and warmed default drawing remain allocation-free. Keep SDL headers in the implementation. See [the API contract](api/typography.md).

| Operation | Contract |
|---|---|
| Point placement | Combine left, center or right with top, middle or bottom. Default to top-left. Use the measured styled bounds for anchoring. For all centered elements, round fractional positions down, including negative coordinates. |
| Measure and fit | Use the same scale, weight, spacing and pixel units. Include the full rendered bounds of Bold strokes. Fitting returns a complete UTF-8 prefix. If the whole line measures within the available width it must fit, including exact equality. |
| Exact-width regression | At default regular 1× spacing, `AB` measures 11 pixels and fits in 11. Test one pixel below, equal and above the measured width for both weights and multiple scales. |
| Rectangle layout | Support no wrap, word wrap and character wrap. Respect explicit newlines and configurable line spacing. When a word exceeds the full line width, fall back to character wrapping without splitting UTF-8 sequences. Clip or use three ASCII periods (`...`) on overflow. Keep all output inside the requested clip. |
| Wrapped measurement | Use the same breaks and dimensions as drawing for identical style, content and constraints. The warmed compatibility grid uses no heap allocations. |

## 4. Sprites and binary assets · D04, D17, D33–D35, D47–D52, D59–D60

Use RGB24 for compiled `Sprite` assets and borrowed views. Support a borrowed `SpriteView` for validated headered or raw bytes. Require the caller to provide byte extent and, for raw data, dimensions and mask information. File reading belongs to hosts. Parse fields bytewise or equivalently without assumptions about host alignment or endianness.

| Byte offset | Length | Meaning |
|---|---|---|
| 0 | 2 | ASCII `A8` |
| 2 | 1 | Format version 2 (`0x02`), independent of library SemVer |
| 3 | 1 | Bit 2 indicates a mask. All other bits must be zero. |
| 4 | 2 | Width, unsigned little-endian |
| 6 | 2 | Height, unsigned little-endian |
| 8 | Variable | Color plane followed by optional opacity mask |

For N pixels, require exactly 3 × N bytes of row-major R, G, B triples without padding. An optional LSB-first mask follows with ceil(N / 8) bytes. One means opaque. Black is a valid color. Check dimensions, arithmetic and exact size before borrowing any payload, including on 32-bit hosts. Reject reserved bits and unsupported versions.

Tools expand RC1 LSB-first indices through a supplied ramp. One bit maps to 0 and 7, two bits to 0, 2, 5 and 7, three bits to 0 through 7. Preserve masks and hidden colors. Applications rebuild themed sprites on palette changes.

Support integer scale, horizontal and vertical flips, 0°, 90°, 180° and 270° turns, and opacity through sprite styling. Apply flips in source coordinates, then rotate clockwise, then scale. Transform the mask with the pixels. Quarter turns swap rectangular dimensions. Render without an intermediate image.

**RNET migration example.** A 16×16 unmasked two-bit icon takes 64 raw bytes or 72 with the header. Levels 0, 1, 2, 3 use legacy RNET byte `0x1B` and Amber8 byte `0xE4`. Use an explicit RNET storage format version to identify legacy encoding. Byte length cannot distinguish formats. During integration, convert legacy saved icons and built-in assets once, record the new version and skip already migrated icons. Verify all byte values and guard against double conversion. Preserve RNET's zero-level transparency and brightness semantics separately from storage order. Keep migration and transport code in RNET.

## 5. Input, components and layout · D20–D25, D53–D56

Applications draw immediately and supply data. Components retain presentation state such as focus indication, selection, cursor and scroll offsets. Applications route platform-independent events, manage focus and implement shortcuts. Host adapters translate key press and release, modifiers, UTF-8 text input, mouse movement and clicks, touch, drag and wheel events. Represent input as a C++17 `std::variant` of strongly typed event payloads. Keep text input distinct from key events. The host supplies the clipboard interface. Applications own data providers and must keep them alive while components borrow references.

| Component | Behavior |
|---|---|
| Widgets and menus | Under D64 use [widget metrics](api/widgets.md#sizing-and-measurement) for measurement, rendering, scrolling, paging and hit testing. Keep default pixels unchanged. Support explicit toggle rectangles, label and button weight, button alignment and normal and disabled text opacity. Retain labels, buttons, meters, toggles, command rows and fixed scrolling menus. Under D65 expose next(), previous(), first() and last() alongside keyboard navigation. Preserve disabled-item skipping, wraparound and the no-selection sentinel. Titles borrow application storage. |
| `TextInput` | Edit a single line in an application-owned buffer with explicit capacity and configurable byte and character limits. Enforce both active limits for typing and paste. Support insertion, deletion, Home, End, UTF-8-aware movement, word navigation and deletion, Shift selection, select all, cut, copy and paste. Keep the cursor visible with horizontal scrolling. Provide filtering, masking and configurable blink using host time. Preserve valid UTF-8 at buffer boundaries. |
| `ScrollView` | Track an offset into clipped application content. Keep the offset valid when the viewport or content changes. |
| `ListView` | Request visible rows from a borrowed provider, retain selection and scrolling state, and handle empty or shrinking lists without reading invalid rows. |
| `Scrollbar` | Reflect viewport, offset and content extent. Handle empty content and fully visible content without division by zero. |

Support absolute placement alongside region splitting, padding, margins, centering, alignment, equal rows and columns and proportional sizing. Keep layout arithmetic independent of persistent UI hierarchies.

## 6. Timing, effects and hosts · D01, D30–D32, D57

Use host-provided monotonic milliseconds for animation start, rate changes, stopping, deadline queries and ticks. Retain skipped stale samples, a single completion sample and the idle deadline sentinel. Under D63, experimental [adaptive frame control](api/animation.md#optional-adaptive-rate) accepts a CPU target, FPS bounds and a minimum sampling interval in milliseconds (default 2000, minimum 1). Support runtime reconfiguration, fixed rates and recovery without permanently reducing the requested maximum.

Glow and scanlines are experimental in 1.0 and start disabled. Adjust each independently. Disabled effects must incur no additional rendering or buffer cost. Measure enabled effects separately. Cover the full affected area when an effect changes neighboring pixels, using a full update if needed.

Hosts preserve logical aspect ratio with nearest-neighbor sampling, integer scaling by default and letterboxing. Map physical pointer positions through the displayed viewport into logical coordinates. Verify edges and letterbox areas. Keep SDL3, browser and Pi APIs out of shared drawing.

### RC4 display and rendering contract · D68–D93

Follow the [RC4 contract](RC4-API.md) for proportional scaling, downscaling, physical viewport mapping, SDL lifetime, presentation retries, diagnostics and compatibility. Preserve the portable Canvas interface and exact output. The optional SDL3 package adds its own umbrella. Keep experimental integrations opt-in and preserve all existing include paths. The [RC4 validation plan](ROADMAP.md#rc4-milestones) governs promotion.

## 7. Distribution and compatibility · D05, D06, D26–D30, D36, D37, D58

Expose compile-time version information in `version.hpp`. Maintain a changelog and migration guide. Distribute independent, versioned core and optional backend packages through GitHub releases. Changing repository visibility requires separate approval. Include headers, documentation, examples, license, version information and changelog in each package. Carry attribution and the source revision with derived code. Keep the core usable without host SDKs, the reference snapshot or the development checkout.

Protect documented source usage and stable RGB assets throughout 1.x. Review intentional visual changes explicitly. Deprecate with a migration path before major-version removal. Experimental interfaces may evolve. The [roadmap](ROADMAP.md) defines compatibility checks, platform evidence and release gates.

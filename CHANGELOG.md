# Amber8 changelog

## 1.0.0-rc.5

- Use SDL3_ttf for the default pixel grid and sized TrueType faces. Add prepared labels, mixed runs, widget and field font selection, configurable fallback and the interactive reading comparison. The full library now requires a [runtime link step](docs/USING-AMBER8.md).

## 1.0.0-rc.4

- Accelerate large translucent Canvas fills while preserving pixel rounding, clipping and dirty bounds. Existing drawing calls and packed assets are unchanged.
- Support SDL3 Display and input translation through `<amber8/sdl3.hpp>` in the optional SDL3 bundle. Keep the original include paths, constructor and manual presentation calls.
- Add automatic Canvas presentation, texture recovery, renderer selection, proportional scaling, optional downscaling, window controls and diagnostics. Map input through the presentation viewport.
- Keep Effects and its Display overload, AdaptiveRate and SDL event waiting experimental. Core remains SDL-free. See [migration](docs/MIGRATION.md) and [package contents](docs/RELEASE.md).

## 1.0.0-rc.3

- Add `ToneRamp` and `toneRamp(background, ink)` alongside the existing eight-level ramp. RC2 callers need no changes.
- Preview E Ink in the showroom, compare 1–4 bit artwork, and inspect ANAKRON and Atkinson Hyperlegible Next alongside the original 5×7 text. The public font API stays unchanged.
- Cross-compile the SDL3 showroom and headless suite for ARM64 Linux on a Mac. Keep original Zero W builds separate.
- Document the standalone Sound Rescue compression trial and remaining hardware checks.

## 1.0.0-rc.2

- Add `Menu::next()`, `previous()`, `first()` and `last()` for custom controls. Keyboard bindings stay unchanged.

- Add configurable widget sizing, measurements, explicit toggle rectangles, text weight, button alignment and button text opacity. Existing widget calls retain their default appearance.

- Keep AdaptiveRate optional. Add runtime CPU and FPS goals, configurable sampling intervals (default 2 seconds), fixed-rate bounds and gradual recovery from temporary stalls. Preserve the two-argument constructor.

- Replace canvas palettes and indexed drawing with direct RGB and per-group `WidgetStyle`. New canvases and clears default to black, drawing to white. Applications choose themes and invalidate after switching. See [migration](docs/MIGRATION.md).

- Add clipped 1:1 `blit` for RGB sprites, canvases, views and strided 32-bit pixel sources. Sound Rescue uses it for its scrolling panorama. Canvas retains ownership of its framebuffer.

- Breaking prerelease change under D60. Sprites store RGB triples with an optional binary mask. The v2 reader rejects v1. See the [migration guide](docs/MIGRATION.md) for conversion.
- The experimental editor now lives with the pixel art examples. Both editors export RGB C++ headers. Packed source art and the example radio wire format stay LSB-first.

## 1.0.0-rc.1

- Phase 6.9 ships a portable core and a self-contained experimental SDL3 bundle. See the [package guide](docs/RELEASE.md) for verification and build commands.

- Phase 6.1 introduces the portable umbrella header, geometry helpers, validated style types, typed results and compile-time version information.
- Canvas accepts typed points and rectangles for basic drawing. See the migration guide for positional calls removed by RC1.
- `make test-api` checks the isolated C++17 consumer, header independence, compile-time rejection and runtime validation.

- Phase 6.2 makes Canvas move-only. Replace implicit copies with `clone()` and recreate views after ownership transfers.
- [CanvasView and partial updates](docs/api/canvas.md) add nested clipping, fixed-capacity update lists and retryable presentation. The SDL showroom uses automatic upload bounds for Spectrum.

- Phase 6.3 adds [typed colors, palettes, shapes and opacity](docs/api/colors.md). Wrap numeric drawing colors in `Color{...}`. Use `std::uint32_t*` for raw framebuffer access. Palette changes request a full repaint.
- Experimental glow and scanlines are opt-in through `<amber8/effects.hpp>`. Measure them separately with `make benchmark-effects`.

- Phase 6.8.1 adds a [station directory](docs/SHOWROOM.md#station-directory) to both showrooms and a native fullscreen readback tour.
- Phase 6.8 adds the [application guide](docs/USING-AMBER8.md), [header inventory](docs/API.md), [timing reference](docs/api/animation.md) and [migration guide](docs/MIGRATION.md). Replace positional pixel, rectangle, line and custom-ramp sprite calls with typed arguments. Packed sprite arrays remain compatible.
- Phase 6.7 migrates [widgets and menus](docs/api/widgets.md) to Point and Rect and adds TextInput, ScrollView, ListView and Scrollbar. Applications supply editable storage, list data and clipboard access.
- Phase 6.6 adds [typed events](docs/api/input.md) and [layout and viewport mapping](docs/api/layout.md). SDL and browser displays now share integer scaling and reject letterbox hits.
- Phase 6.5 adds [sprite transforms and binary views](docs/api/sprites.md), checked raw and v1 readers, paired fixtures and a caller-buffer writer. Existing compiled sprite headers remain usable.
- Phase 6.4 replaces positional text arguments with [TextStyle and typed placement](docs/api/typography.md). Fitting and measurement now share scaled glyph bounds, including Bold expansion. Added nine anchors, word and character wrapping, line spacing, clipping and ellipsis.

See the [guide](docs/api/geometry.md) and [roadmap](docs/ROADMAP.md) for current coverage and remaining validation.

# Amber8 · Phase 5 in progress

A header-only C++17 software renderer for Raspberry Pi applications. The frozen Phase 0 harness remains the pixel oracle.

See [architecture findings and decisions](ARCHITECTURE.md) for the Pi measurements, trade-offs and reasons to revisit the design.

## Native SDL3 showroom

Install a C++17 compiler, Make, pkg-config and SDL 3.2 or newer development files (Debian 13 has libsdl3-dev). The optional backend lives in backends/sdl3. The header-only core, native baseline tests and browser builds remain independent of SDL. For a custom installation set SDL_CFLAGS and SDL_LIBS and make the runtime library available to the loader.

    make sdl3
    ./build/showroom --2x
    ./build/showroom --fullscreen

Use make showroom for a resizable 640×360 window. F11 toggles fullscreen. The display uses nearest-neighbor integer scaling and centered black bars, falling back to proportional shrinking only below the logical size. Interactive mode requests VSync unless --no-vsync is supplied.

| Keys | Operation |
|---|---|
| 1–6 | Receiver, widgets, frozen text, font, symbol atlas, pixel art |
| 7 | Start a 15-second spectrum sweep, initially in Auto mode |
| 8 | Open [Sound Rescue](examples/rescue/README.md) in the native showroom |
| 9 or E in Pixel art | Open the 16×16 pixel editor |
| A in Spectrum | Recalibrate Auto mode |
| Left, Right / Space in Spectrum | Switch to manual rates (5, 15, 30 FPS) and restart / replay |
| Arrows, Tab, Shift+Tab, Home, End | Move focus in receiver and widgets |
| Enter, Space | Activate, adjust or mute |
| T | Cycle the palette except on the frozen text scene |
| Up, Down | Resize both Regular and Bold samples on the font scene |
| C | Toggle a crosshair that tracks the mouse without uploading pixels |
| F9 | Blank once, then consume the first key or mouse button to wake |
| Escape, Q | Exit while awake |

The native host and browser share examples/showroom/show.cpp. The radio demo and experimental RNET codec are in examples/radio. Pixel artwork is in examples/pixelart. Search, copy, custom text input and the browser sprite controls live in backends/wasm. F9 is application blanking. Physical HDMI power control is outside the SDL adapter.

### Native pixel editor

Run `./build/showroom --editor --2x` after `make sdl3`, or press **9**. Amber8 draws the editor directly on its 640×360 canvas. Custom icons remain separate from the font.

Drag to paint, right-drag to erase and click a shade to select it. The keyboard controls are arrows to move, Space to paint, X to erase and Tab or Shift+Tab to cycle shades. U undoes a stroke, N clears the grid and R restores the star. Press 6 to compare the current icon at three bit depths and E to resume editing.

S saves one 128-byte masked sprite to `icon.a8` and L loads it. H exports `icon.hpp` with a C++17 `mySprite` definition. Both files use the SDL preference directory for tiroknee/Amber8. The console reports each saved path. Saving or exporting again replaces the corresponding file. Save before quitting.

The portable component in `include/amber8/pixel_editor.hpp` accepts logical coordinates and commands. The SDL3 host handles window scaling, shortcuts and file access.

### Sound Rescue

Run `make rescue` or press **8** in the native showroom. Press **1**, **Enter**, then hold **W** to take off in Free Play. Fly with WASD, hold Shift to boost, and hold Space to lower the basket. Release Space to lift. Esc pauses, Enter resumes, and Esc from pause or mode selection returns to the showroom or exits standalone play. See the [flight guide and performance tests](examples/rescue/README.md).

### Adaptive playback on native SDL3

Press **7** for Spectrum. Auto starts at 5 FPS and uses 25% of one core as its default CPU target. The current Zero W test service overrides it with `--cpu-budget 50`. Space replays with the last selection. **A** starts fresh. Left and Right select fixed rates outside the budget. The browser retains manual rates because its host does not supply process CPU time.

    ./build/showroom --fullscreen --adaptive-check --cpu-budget 25
    SDL_VIDEO_DRIVER=kmsdrm ./build/showroom --fullscreen --input-wait --adaptive-check --cpu-budget 25

Run the second command on an available Pi console. Leave the screen visible and input untouched. The check prints JSON lines for one learning sweep, two follow-up sweeps and idle. The 15-second timeline stays fixed. Presents include both endpoints. Compare CPU and frame counts for the follow-up sweeps after the rate settles. The ordinary --animation-check still tests fixed rates.

Native Spectrum redraws and uploads changed regions by default. Pass `--full` to reproduce the full-frame path. Other scenes and the browser retain full uploads. To compare both budgets with the same binary on a free Pi console, run

    for budget in 25 50; do
      for mode in full partial; do
        SDL_VIDEO_DRIVER=kmsdrm ./build/showroom --fullscreen --input-wait --adaptive-check --cpu-budget "$budget" --"$mode" > "build/$mode-$budget.jsonl"
      done
    done

Each sweep reports `uploaded_pixels`, the sum of texture rectangle areas passed to SDL. See [Zero W results](ARCHITECTURE.md#partial-spectrum-updates-on-the-zero-w).

The [controller](include/amber8/adaptive.hpp) consumes elapsed wall time, process CPU time and completed frame intervals. The host samples after at least two seconds of playback. The controller estimates a whole-number rate assuming locally proportional cost, reserving 3% of the budget when raising it. It lowers the rate on overspend and limits future attempts after missing over 3% of scheduled frames beyond one frame of tolerance. Recalibrate after a display or workload change. Rates range from 1 FPS to the lower of 60 and the rounded reported refresh rate (60 if unknown). The budget accepts integer percentages from 1 to 100. It is a feedback target. Startup, load changes and even the minimum rate can exceed it. GPU time and compositor CPU are outside the process measurement.

### Scheduled playback

Select Spectrum in the browser (`#spectrum`) or press 7 in the native showroom. The rate label shows the requested rate. Space replays, as does tapping the browser canvas. Selecting another scene cancels the scan. The native host suppresses draws while hidden or blanked. Elapsed time continues so wake resumes at the current position or the final frame.

Include `<amber8/animation.hpp>` for the portable scheduler. Call `start(nowMs, fps, durationMs)` with monotonic milliseconds and a rate from 1 to 1000. Call `tick(nowMs, positionMs)` to consume the first frame immediately. Draw only when it returns true. Use `waitMs(nowMs)` as the maximum input wait, taking the earliest active deadline when combining animations. Zero means due and -1 means inactive. Late calls skip obsolete samples. The last tick delivers the exact duration then goes idle. Call `stop()` to cancel.

On a free Pi console, leave input untouched during the 55-second trial.

    SDL_VIDEO_DRIVER=kmsdrm ./build/showroom --fullscreen --input-wait --animation-check

Each JSON line reports the target, elapsed milliseconds, SDL presents and process CPU percentage of one core. The trial includes five seconds idle on Receiver, three complete sweeps at increasing rates, then five seconds idle on the final frame. Playback uses the interactive VSync request. Pass `--full` to reproduce the original full redraw and upload trial. The frame count includes both endpoints. Physical refresh and input latency require separate tests.

### Testing and performance

    make test-sdl
    ./build/showroom --test
    ./build/showroom --idle-check
    make benchmark-sdl

The first command uses SDL's dummy software driver. The second exercises a real window with resize, fullscreen and renderer readback. Use a desktop that accommodates 1366×768 for the resize test. Tests inject app events, compare RGB output including letterboxing and count idle, wake, overlay and reset work. The normal event loop blocks in SDL_WaitEvent. The idle check uses a timed wait over three seconds after a half-second settling period. Leave the window undisturbed.

The benchmark requests VSync off, advances the receiver selection 30 times to warm up, then times 300 iterations. build/sdl.json records wall times for drawing, texture update, composition and SDL_RenderPresent. SDL may defer work until presentation. Pipeline throughput excludes event pumping and does not measure physical refresh or input latency. On Linux RSS includes the windowing stack. benchmarks/sdl-cloud.json records an x86-64 virtual X11 run with SDL_RENDER_DRIVER=software and two SDL_FRAMEBUFFER_ACCELERATION settings.

### Pi Zero 2 W validation pending

On a local Raspberry Pi OS Lite console with SDL3 KMSDRM support and an available DRM device, try

    SDL_VIDEO_DRIVER=kmsdrm ./build/showroom --fullscreen

Check output geometry and fullscreen input. Repeat --idle-check and --benchmark with --fullscreen. Log renderer, refresh, temperature and throttling. Compare software with SDL_FRAMEBUFFER_ACCELERATION=0 to the available accelerated renderer. Measure physical refresh cadence, input latency, hardware standby and sustained memory on the Pi before assessing the 60 Hz, 30 FPS sustained, 2% idle CPU and 32 MiB goals.

## Indexed pixel art
See [MeshCore sizing and RNET bitmap v1](MESHCORE.md) for the proposed on-air format and its offline tests.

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
- Run python3 tools/art.py to regenerate the original demo assets. make test-browser compiles the downloaded star headers and compares their bytes with the generated examples. Run make test-web for native and WASM comparison in all three themes.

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

Edit tools/symbols.py and run `python3 tools/symbols.py` to regenerate the checked-in C++ tables and search metadata. Rebuild and run native, WASM and browser checks after changes. The reference renderer and snapshots stay frozen.

## Interactive showroom

Run `make web` with Emscripten 4.0.15 on PATH and Python 3. The resulting build/index.html embeds the C++17 WASM renderer and license. It needs no network or external assets. Open in a local browser or serve the build directory on loopback with `python3 -m http.server 3000 --bind 127.0.0.1 --directory build`.

Choose Receiver, Widgets, Reference, Bitmap text or Symbols. Open #font to compare Regular and Bold with the same 24-character sample at 1× through 4×. Click the display to focus it. Arrows and Home/End select controls, Enter activates them and Space toggles a channel in Widgets. Escape releases focus and Tab visits page controls. Click a receiver command or widget row to activate it directly. Phosphor, Amber and Ice apply to the receiver, widgets and font specimen. The Reference fixture keeps its reference colors. Hover or tap to inspect RGB values. Save PNG exports the original 640×360 pixels.

The footer counts successful WASM draws and requestAnimationFrame canvas writes separately. Multiple inputs can share one canvas write. Idle pages schedule no continuous loop. Last render time covers the WASM call only. Browser timer precision varies. Neither counter measures monitor refreshes or Pi throughput.

## Cross-platform checks

- `make test-web` uses GCC, em++, Node and UTC. The same event stream drives the native executable and the actual single-file showroom module. A second test-only module includes the pinned Phosphor controller for menu and lake checks. Tests compare every update decision and every emitted pixel on little-endian hosts, reporting the first mismatch. Text, menu and lake also match the frozen PPMs. Counts are written to build/parity.json.
- `make test-browser` needs Chromium and Python Playwright. It injects the generated HTML into an offline page, checks canvas bytes, navigation, themes, inspection, narrow layout and PNG export, and saves build/showroom.png.
- `make test` and `make benchmark` remain native-only. No browser dependencies enter the library. Keep generated web files out of Git.

## Receiver demo

Run `make demo` on a desktop with Python 3 and Tk. The optional Tk window forwards keys to a persistent C++ process. All drawing and state changes happen in C++. Frequencies and levels are synthetic.

- Arrows and Tab move focus with wraparound. Shift+Tab reverses it. Home and End jump to the first and last enabled entries.
- Enter or Space activates Tune, Monitor, Theme or Reset. Tune cycles three channels. Reset restores the receiver defaults while preserving focus. Escape exits.
- Headless capture works with `make build/receiver` followed by `./build/receiver Right Right Return > build/amber.ppm`.

## Widget API

Include `<amber8/menu.hpp>`. Construct `amber8::Widgets ui{canvas, amber8::amber}` for label, button, meter and toggle drawing. Palettes are values with paper, text, accent, muted and track colors. Choose phosphor (default), amber, ice or supply five RGB words. Clear to the theme paper before each complete repaint.

```cpp
using namespace amber8;
Menu<3> menu{std::array<Item,3>{{{"TUNE"}, {"SCAN", false}, {"SETTINGS"}}}};
auto action = menu.press(Key::down); // skips SCAN
menu.list(ui, 24, 80, 180, 2);       // keep focus in a two-row window
```

Menu copies the items and borrows their title strings. Keep those strings alive. selected() returns a zero-based index or N if no item is enabled. Use row() for horizontal commands or list() for vertical menus. The host handles Action::activate and Action::back. Invalidate on Action::moved and visible model changes. See examples/radio/receiver.hpp for the complete loop.

Tests compare all four 640×26 Phosphor command strips on identical backgrounds, exercise navigation and palette changes, and include the receiver in the allocation counter. The receiver benchmark (build/widgets.json) advances focus and paints a full 640×360 frame per sample using the same timing method as the core tests. It excludes Tk and stream output. Its workload differs from the full Phosphor scene.

## Standalone core

Copy include/amber8 with its MIT license into your include path. The default canvas owns one contiguous 921,600-byte framebuffer of 0x00RRGGBB words. Pass unsigned 16-bit width and height to change dimensions. All drawing clips to canvas bounds. Coordinates are integers, rectangles are filled and lines include both endpoints. Amber8 Font is the built-in 5×7 bitmap typeface derived from Phosphor. Its digit 8 also supplies the showroom mark. It supports all 95 printable ASCII characters. The Phosphor uppercase and digits are unchanged. Amber8 uses a true tilde in place of the original degree placeholder. Allow eight rows per line at 1× for the 5×7 glyphs plus descenders. Extended UTF-8 support is described above. Scale and spacing are unsigned, spacing is in unscaled columns.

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

Call dirty.invalidate() on state changes from the same thread. The first paint is pending automatically. Build the standalone example with `make build/frame` and run `./build/frame > build/rnet.ppm`. Only the tests and Phosphor benchmarks need the reference snapshot.

## Phase 1 checks

Tests compare Amber8 output against baseline/text.ppm and compare individual operations against lake::Frame and rescue::coast::Coast. A global new/new[] counter checks 100 redraws after setup. Full lake and post-processed menu scenes remain Phosphor-only workloads.

The paired text benchmark runs two separate executables with identical prebuilt labels. See build/amber8.json and build/phosphor.json for current measurements and benchmarks/cloud.json for a recorded run. Each uses 30 warmups and 300 measured draws. RSS includes each entire process. Phase 0 constructs strings per draw and loads additional controller state, so use the paired executables for direct comparisons. Timing varies with host load.

## Run offline

From this directory on Linux with GCC, GNU Make, coreutils and cmp, run

    make test
    make benchmark

Tests compare fresh binary RGB PPM files in build/ against baseline/ byte for byte. Benchmark prints and saves build/results.json. Run from a fresh unpack when changing compiler flags. No SDL, network, assets or accounts required.

## Reference and attribution

[Phosphor a2bdb4f](https://github.com/tiroknee/phosphor/tree/a2bdb4f3d55b8a9222dbb458101089c68367af37) by tiroknee, copyright 2026, [MIT](reference/LICENSE). The reference/core directory is an unmodified copy of src/core at reference/REVISION. Both targets check the snapshot manifest. No rendering code has been extracted. Upstream AGENTS.md, CONTRIBUTING.md and PROJECT.md informed the separation of core and hosts.

## Workloads

All captures use 640×360, seed 8, UTC noon on January 1, 2025, frozen interaction time and disabled scene animation. Pixels precede host cursor and brightness operations.

- Text clears a lake::Frame and draws a title and twelve sample radio rows using Frame::text.
- Menu opens the real Lakeside menu with Space and forces a full Controller render including its background.
- Redraw invalidates the default lake clock every iteration, including scene and effects. This measures full regeneration of a fixed view.
- Idle checks the menu's initial paint, 1,000 polls at 1 ms increments, two coalesced invalidations, return to idle and a minute change. Cursor blinking is separate from pixel updates.

## Measurement

baseline/cloud.json records one x86-64 Linux cloud run with GCC 14.2 and -O2. Each scene gets 30 warmups and 300 steady-clock samples. The median averages the middle pair. p95 uses nearest rank. Uncapped render FPS divides sample count by total timed seconds. Timing includes invalidation where applicable and excludes setup, file output and presentation. Linux getrusage reports whole-process high-water RSS in KiB including idle checks and fixtures. Shared host load can affect timing. Pixel comparisons are strict and floating-point differences on other targets need investigation.

Phase 0 skipped upstream suites (unchanged source), WASM, SDL3, browser, ARM emulation and physical Pi Zero 2 W. No displayed FPS or hardware performance is inferred. See [roadmap](ROADMAP.md).

### Isolate the cost of redundant redraws

With SDL3 development files installed, run the following from the repository root.

    mkdir -p build
    c++ -std=c++17 -O2 -Iinclude -Ibackends benchmarks/redraw.cpp $(pkg-config --cflags --libs sdl3) -o build/redraw
    SDL_RENDER_DRIVER=software SDL_FRAMEBUFFER_ACCELERATION=0 ./build/redraw

The receiver stays visually identical. Each three-second trial schedules 180 checks and forces a redraw at 60, 0 or 1 Hz. Compare process CPU as a percentage of one core. The actual presentation count indicates how many frames were submitted. The normal interactive host blocks on events and can spend less CPU at idle. This experiment excludes compositor and GPU costs and does not measure power or panel refresh.

## Phase 5

See the [RNET comparison and Pi workflow](benchmarks/compare/README.md).
Run `make benchmark-compare && make report` for the headless comparison.
Results stay in build/compare. Physical Pi and display validation remain open.

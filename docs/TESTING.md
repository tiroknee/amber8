# Testing and benchmarks

For a physical Zero W comparison run `make benchmark-pair-zero` with HDMI connected. It pauses and restores the showroom for each pass. Use `make benchmark-standard` for a local headless run. See the [standard suite](../benchmarks/standard/README.md) for fixed rates, missed deadlines, memory and the original Zero W SSH procedure.

For a [Mac to ARM64 cross-build](../README.md#cross-compile-for-64-bit-raspberry-pi-os-on-a-mac), run `make test-arm64` for the SDL3 showroom and renderer selection tests and `make benchmark-standard-arm64` for headless timing over SSH. Both run temporary binaries on the board. Run `make test` separately for the native core and standalone API checks.

Use [the repeatable Pi 3 HDMI benchmark](../benchmarks/standard/README.md#repeatable-pi-3-hdmi-comparison) for release comparisons. See the [M4 renderer trials](RC4-RENDERER.md) for the separate KMSDRM, desktop and software comparisons.

## RC4 display checks

Run `make test-sdl` for standalone SDL3 headers, the software showroom, renderer selection, multi-window presentation, mixed Effects includes and recovery tests. On an active windowed desktop run `make test-sdl-desktop` separately. It opens a real window, requests a smaller size, enters fullscreen briefly and restores the window. Check the reported driver, renderer, viewport, upload count and window sizes. Synthetic center clicks test coordinate mapping. Record any window-manager restrictions and test physical density changes separately. See [M7 results](RC4-VALIDATION.md).

For the RC3 comparison build tag `v1.0.0-rc.3` separately. Run the software tour below on each build with distinct new output directories and compare every BMP. Compile the tagged `examples/sdl3/main.cpp` unchanged against the staged RC4 SDL3 files using both `-Iinclude` and `-Ibackends`.

## RC2 regression

Run `make benchmark-blit` for a 640×360 camera moving across a synthetic 2,986×360 panorama. It compares 300 full frames with manual row copies after 30 warmups, alternating measurement order. Run `make benchmark-rescue` for seeded game parity. Native and WASM tests cover padded rows, nested clipping, overlapping moves, masked subrectangles and pending updates.

All 14 logical BMPs from the SDL dummy/software tour matched a separate build of tag `v1.0.0-rc.1` byte for byte, including art and editor. See the [sprite benchmark](PERFORMANCE.md#rc2-sprite-comparison). This comparison does not cover physical presentation.

## Phase 6.8.1 showroom regression

`make test-sdl` routes synthetic text, navigation, scrolling and focus through the SDL application. `make test-web` compares the shared directory frames across native C++ and WebAssembly. `make test-browser` exercises filtering, deletion, empty results and selection in Chromium.

After building with `make sdl3`, run `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software build/native/showroom --tour build/tour` with a fresh output path. This compares all scaled RGB pixels and black bars against the framebuffer before saving each logical BMP. It covers receiver navigation and wake, widgets, the reference frame, type, symbols, art, Spectrum, the editor, four directory states and a seeded rescue preview. It requires at least 640×360. The tour uses synthetic events and leaves scores alone. See the [Zero W procedure](../tools/pi/PI.md) for the physical display path.

## Phase 6.8 consumer checks

`make test-api` checks the header inventory, umbrella boundary and each standalone public or experimental include. It builds and runs every C++ example in the staged README, API overview and consumer guides, verifies the battery meter output, then rebuilds the independent status consumer and compares both reviewed frame hashes. Examples run under a temporary build directory. A changed hash requires visual and source review.

For a new independent trial run `python3 tests/core/api.py --stage` from the checkout. This creates `build/consumer/` and refuses an existing directory. It contains only the include tree and consumer documentation with illustrations. Checkout-only links are labeled as such. Supply a fresh agent only that directory and a compiler. See the [trial record](COMPATIBILITY.md) for the prompt, commands and remaining checks.

## Run offline

From the repository root on Linux with GCC, GNU Make, coreutils and cmp, run

    make test
    make benchmark

Tests compare fresh binary RGB PPM files in build/ against baseline/ byte for byte. Benchmark prints and saves build/benchmarks/results.json. Run from a fresh unpack when changing compiler flags. No SDL, network, assets or accounts required.

## Phase 6.1 API checks

`make test` includes `make test-api`. This check needs Python 3 and the configured C++17 compiler. It stages portable headers, license and consumer documentation into a temporary directory under `build/native/`, compiles each public include independently and links two consumer translation units in debug and release modes. It checks expected compilation failures, assertion paths and release clamping. The native core suite separately counts allocations around repeated typed drawing and result use.

## Phase 6.2 views and presentation

`make test` runs `tests/core/views.cpp` for moves, cloning, nested clipping, extreme coordinates, automatic and explicit updates, overflow to full frame, failed submission and idle behavior. The core allocation counter also covers views and presentation. Spectrum applies only the reported regions to a synthetic texture and compares every result against full rendering. The isolated consumer suite builds and runs the geometry and Canvas guide examples.

`make test-web` also runs the view checks under Node with exceptions disabled. Native builds with exceptions test restoration after a thrown callback. `make test-sdl` checks the showroom partial-upload path with a dummy display.

## Phase 6.3 rendering

`make test` checks RGB defaults, independent widget styles, explicit repaint requests, shape coverage and clipping, opacity, sprite masks and effect retries. The core allocation test exercises the enabled filter after setup. `make test-api` also compiles the [color guide](api/colors.md) examples. `make test-web` compares native and WASM output pixel by pixel for synthetic shape and filter fixtures, in addition to showroom parity.

`make benchmark-effects` writes `build/benchmarks/effects.jsonl` for disabled, glow-only, scanline-only and combined filtering at 640×360. The benchmark uses 10 warmups and 100 full-frame submissions per configuration, with 50% glow and 25% scanline strength when enabled. Timings include pending-region handling and a minimal host callback. They exclude scene drawing, SDL uploads and panel refresh.

## Phase 6.7 widgets

D64 adds native and WASM checks for custom sizing, measurement, alignment and opacity, menu layout, gaps, pointer selection, scrolling and paging. Compare the default SDL tour and original widget fixture bytes before and after a sizing change.

`make test` covers UTF-8 boundaries, byte and character limits, synthetic clipboard failure, selection, filtering, masking, scrolling, blink timing, clipped rows and a shrinking million-row provider. The allocation counter exercises all four components. The original menu strip and receiver comparisons remain active. `make test-web` compares native and WebAssembly widget pixels. `make test-api` builds the [guide examples](api/widgets.md) and rejects positional calls, temporary providers and editor copies. Clipboard tests use a synthetic host implementation and leave the system clipboard untouched.

## Phase 6.6 input and layout

`make test` replays synthetic key, text, mouse, touch, drag and wheel events. It checks partition coverage, alignment, overflow, viewport boundaries and allocation-free mapping. `make test-api` builds both guides and rejects mismatched payloads, axes and geometry. `make test-web` compares native and WebAssembly replay output. `make test-sdl` checks synthetic high-DPI input, letterbox rejection, editor clicks and cursor motion on a software renderer. `make test-browser` checks the CSS canvas against logical edges and exercises mobile-sized output in offline Chromium. These tests do not measure physical input latency.

## Phase 6.5 sprites

`make test` checks the [raw and v2 fixture pairs](../tests/fixtures/sprites/README.md), malformed lengths, flags, byte order, overflow, borrowed storage and writer output. RC1 conversion tests retain the old packed fixtures. RGB compiled and borrowed images with and without masks cover all flips and clockwise turns at two scales against independently placed cells. The allocation check includes serialization, parsing and transformed drawing. `make test-web` runs the same fixtures on 32-bit WebAssembly and compares every rendered pixel with native output. `make test-api` compiles the [sprite guide](api/sprites.md) and rejects invalid types and temporary owners.

## Phase 6.4 typography

`make test` checks all nine anchors, negative and odd centering, exact-width fitting, UTF-8 boundaries, hard breaks, narrow boxes, long words and ellipses. The suite compares Bold measurement against the rasterized bounds of every built-in glyph at six scales. The core allocation counter includes wrapped measurement and drawing. `make test-api` runs the [guide example](api/typography.md) and rejects legacy positional styling and mismatched style fields. `make test-web` compares a clipped multiline Bold fixture pixel by pixel with the native build.

## Cross-platform checks

- `make test-web` uses a native C++17 compiler, em++, Node and UTC. The same event stream drives the native executable and the actual single-file showroom module. A second test-only module includes the pinned Phosphor controller for menu and lake checks. Tests compare every update decision and every emitted pixel on little-endian hosts, reporting the first mismatch. Text, menu and lake also match the frozen PPMs. Counts are written to build/web/parity.json.
- `make test-browser` needs Python Playwright with a matching Chromium install (`python3 -m playwright install chromium`). It injects the generated HTML into an offline page, checks canvas bytes, navigation, themes, inspection, narrow layout and PNG export, and saves build/native/showroom.png.
- `make test` and `make benchmark` remain native-only. No browser dependencies enter the library. Keep generated web files out of Git.
- `make test-sdl` runs the native showroom with the SDL dummy display and software renderer.
- `make test-pi` checks the ARMv6 build in QEMU using the [local Pi setup](../tools/pi/PI.md).
- `make benchmark-rescue` compares the game renderers. See [Sound Rescue](../examples/rescue/README.md).

## Phase 1 checks

Tests compare Amber8 output against baseline/text.ppm and compare individual operations against lake::Frame and rescue::coast::Coast. A global new/new[] counter checks 100 redraws after setup. Full lake and post-processed menu scenes remain Phosphor-only workloads.

The paired text benchmark runs two separate executables with identical prebuilt labels. See build/benchmarks/amber8.json and build/benchmarks/phosphor.json for current measurements and benchmarks/results/cloud.json for a recorded run. Each uses 30 warmups and 300 measured draws. RSS includes each entire process. Phase 0 constructs strings per draw and loads additional controller state, so use the paired executables for direct comparisons. Timing varies with host load.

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

    mkdir -p build/benchmarks
    c++ -std=c++17 -O2 -Iinclude -Ibackends benchmarks/redraw.cpp $(pkg-config --cflags --libs sdl3) -o build/benchmarks/redraw
    SDL_RENDER_DRIVER=software SDL_FRAMEBUFFER_ACCELERATION=0 ./build/benchmarks/redraw

The receiver stays visually identical. Each three-second trial schedules 180 checks and forces a redraw at 60, 0 or 1 Hz. Compare process CPU as a percentage of one core. The actual presentation count indicates how many frames were submitted. The normal interactive host blocks on events and can spend less CPU at idle. This experiment excludes compositor and GPU costs and does not measure power or panel refresh.

## Phase 5

See the [RNET comparison and Pi workflow](../benchmarks/compare/README.md).

### E Ink preview

`make test` includes the shared-showroom E Ink check: 16 ordered neutral values, all grayscale preview pixels divisible by 17 in each supported scene and the editor, normal theme return, 1/2/3/4-bit swatches, shared-source quantization, idle suppression, and spectrum partial redraw parity. `make test-web` and `make test-browser` exercise the added theme through their existing entry points. The reference scene and RGB game remain unchanged. These are software checks; they do not test a physical panel or power use. The reading comparison is also covered: its glyphs stay in the 16-tone preview palette, the scene idles without repainting and both hosts have matching scene controls. The ASCII 8×12 specimen also verifies native cells and exact 2× magnification. Both faces are specimens, not a production font API.

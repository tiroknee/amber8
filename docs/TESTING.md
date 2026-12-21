# Testing and benchmarks

## Run offline

From the repository root on Linux with GCC, GNU Make, coreutils and cmp, run

    make test
    make benchmark

Tests compare fresh binary RGB PPM files in build/ against baseline/ byte for byte. Benchmark prints and saves build/benchmarks/results.json. Run from a fresh unpack when changing compiler flags. No SDL, network, assets or accounts required.

## Phase 6.1 API checks

`make test` includes `make test-api`. This check needs Python 3 and the configured C++17 compiler. It copies only the portable headers and license into a temporary directory under `build/native/`, compiles each public include independently and links two consumer translation units in debug and release modes. It checks expected compilation failures, assertion paths and release clamping. The native core suite separately counts allocations around repeated typed drawing and result use.

## Phase 6.2 views and presentation

`make test` runs `tests/core/views.cpp` for moves, cloning, nested clipping, extreme coordinates, automatic and explicit updates, overflow to full frame, failed submission and idle behavior. The core allocation counter also covers views and presentation. Spectrum applies only the reported regions to a synthetic texture and compares every result against full rendering. The isolated consumer suite builds and runs the geometry and Canvas guide examples.

`make test-web` also runs the view checks under Node with exceptions disabled. Native builds with exceptions test restoration after a thrown callback. `make test-sdl` checks the showroom partial-upload path with a dummy display.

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

# Amber8 · Phase 1

A header-only C++17 software renderer for Raspberry Pi applications. The frozen Phase 0 harness remains the pixel oracle.

## Standalone core

Copy include/amber8 with its MIT license into your include path. The default canvas owns one contiguous 921,600-byte framebuffer of 0x00RRGGBB words. Pass unsigned 16-bit width and height to change dimensions. All drawing clips to canvas bounds. Coordinates are integers, rectangles are filled and lines include both endpoints. Text uses the original uppercase 5×7 font. Unknown characters advance without drawing. Scale and spacing are unsigned, spacing is in unscaled columns.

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

Tests compare Amber8 output against baseline/text.ppm and compare individual operations against lake::Frame and rescue::coast::Coast. A global new/new[] counter checks 100 redraws after setup. Menu and lake remain Phosphor-only workloads.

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

Skipped upstream suites (unchanged source), WASM, SDL3, browser, ARM emulation and physical Pi Zero 2 W. No displayed FPS or hardware performance is inferred. See [roadmap](ROADMAP.md).

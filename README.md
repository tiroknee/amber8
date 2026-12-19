# Amber8 · Phase 0

A C++17 baseline for a lightweight Raspberry Pi UI library for RNET and future apps. The reusable API comes after the reference measurements.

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

# Amber8 · Phase 6.2 · 1.0.0-dev

A header-only C++17 software renderer for Raspberry Pi applications. The frozen Phase 0 harness remains the pixel oracle.

## Getting started

Copy [include/amber8](include/amber8/) with its license into your include path. Start with `<amber8/amber8.hpp>` and the [typed drawing](docs/api/geometry.md) and [partial update](docs/api/canvas.md) examples. The [library guide](docs/API.md) covers the canvas, widgets, fonts and sprites.

Run commands from the repository root. Native checks need Python 3, a C++17 compiler, GNU Make, `sha256sum` and `cmp`.

| Command | Purpose |
| --- | --- |
| `make test` | Check native rendering against the frozen reference and baseline images |
| `make benchmark` | Measure headless drawing throughput |
| `make showroom` | Launch the native showroom with SDL3 |
| `make web` | Build the offline showroom at `build/web/index.html` with Emscripten and Python 3 |

## Project guide

- [Showroom controls and setup](docs/SHOWROOM.md) cover the native and browser hosts, pixel editor, radio demo and Sound Rescue.
- [Testing and benchmarks](docs/TESTING.md) lists the platform suites and explains the measurements.
- [Architecture](docs/ARCHITECTURE.md) and [roadmap](docs/ROADMAP.md) record design decisions and open hardware checks.
- [Pi workflow](tools/pi/PI.md) covers cross-compilation, QEMU and deployment.

The shared showroom lives in `examples/showroom/` alongside its `native/` and `web/` hosts. The reusable SDL3 adapter lives in `backends/sdl3/`. Build rules are grouped by task in `mk/`. Generated builds and local measurements go in `build/`. Recorded benchmark runs live in `benchmarks/results/`.

## Build directories

Run `make clean` to remove the four output directories below. Save any benchmark results you want to keep in `build/logs/` first.

| Directory under `build/` | Contents | Clean removes it |
| --- | --- | --- |
| `native/` | Native programs, tests and captured frames | Yes |
| `web/` | Offline showroom, parity tests and browser exports | Yes |
| `benchmarks/` | Benchmark binaries, extracted LVGL, reports and measurements | Yes |
| `pi/` | ARM objects, executable and QEMU boot files | Yes |
| `toolchains/` | Emscripten SDK, browser environment and Pi sysroot | No |
| `dependencies/` | Verified LVGL source archive | No |
| `logs/` | Hardware records, QEMU log and saved experiments | No |

If using the local SDK, run `source build/toolchains/emsdk/emsdk_env.sh` before web builds. Browser tests use `build/toolchains/browser/bin/python` when available and otherwise use `python3`. Override this with `BROWSER_PYTHON`.

## Reference and attribution

[Phosphor a2bdb4f](https://github.com/tiroknee/phosphor/tree/a2bdb4f3d55b8a9222dbb458101089c68367af37) by tiroknee, copyright 2026, [MIT](reference/LICENSE). The reference/core directory is an unmodified copy of src/core at reference/REVISION. The native test and benchmark targets check the snapshot manifest. Upstream AGENTS.md, CONTRIBUTING.md and PROJECT.md informed the separation of core and hosts.

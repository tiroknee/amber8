# Phase 6.8 compatibility audit

**1.0.0-dev · Apple Clang 21.0.0 · arm64 macOS**

The [application guide](USING-AMBER8.md) and [API inventory](API.md) cover the portable C++17 consumer. The [migration guide](MIGRATION.md) identifies changes from the development API. No earlier stable 1.x consumer exists. Keep the independent example and its reviewed frame hashes for subsequent compatibility checks.

## Findings and fixes

- Earlier examples depended on surrounding variables, a downloaded header or a development checkout. The README, application guide, API overview and nine reference pages now have standalone builds. All 20 C++ blocks run against staged headers.
- The former public primitive and custom-ramp sprite overloads still accepted loose numeric styling. D07 calls for removing them before 1.0. The renderer, controls, examples, tests and benchmark adapters now use typed calls. The private line rasterizer retains the original rounding. Existing packed sprite headers still compile.
- The inventory covers the umbrella, 17 stable component headers and three experimental opt-ins. Five implementation headers ship as dependencies. The suite checks separate inclusion, linked translation units, invalid calls, release clamping, debug assertions and experimental exclusions. See [testing](TESTING.md).
- The trial documentation originally showed links to source-only files. Repeatable staging now retains README illustrations and identifies unavailable checkout references as text. The full source tree keeps its original links.

## Independent application trial

A fresh agent started without prior conversation or implementation hints. Its assigned directory contained the include tree, license, README, changelog and consumer Markdown only. It had no project sources, fixtures, prior binaries or agent instructions from the project. The agent was instructed to stay inside the directory. This was a scoped workspace test, without a separate operating-system sandbox. The trial used `build/phase68/trial/`. The reproducible staging command is `python3 tests/core/api.py --stage` with a fresh `build/consumer/` directory.

### Prompt

> Isolated consumer test. Your entire project is the staged directory build/phase68/trial. Use only functions.exec with tools.exec_command setting workdir to 'build/phase68/trial' on every call. Read and write only files inside this directory using relative paths. No parent or repository access, memory, outside examples, network, Git, other agents or coaching. You have a C++17 compiler and only the staged Amber8 headers and documentation. Build and run a small C++17 application with public Amber8 APIs that renders a synthetic 192×80 status screen and updates it after a state change. Save binary RGB PPM files before.ppm and after.ppm. Show a fixed STATION 7 heading and change WAIT to READY. A filled indicator at (144,40) of size 32×20 must change from #e09020 to #30c060. Use a dark background. Choose the rest yourself. Leave your source and outputs in the project. Report commands, results, and documentation gaps, if any.

### Build and result

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Iinclude main.cpp -o station && ./station
```

The [submitted source](../examples/status/main.cpp) compiled and ran on its first attempt. The agent reported no documentation gaps affecting the build. The application uses the umbrella and standard file output. It produced exactly two successful submissions across three calls, including an idle call. Both files are binary P6 images of 46,094 bytes. A separate check constructed the expected RGB rows directly from the 5×7 glyph masks, solid rectangles and specified coordinates. All 15,360 pixels in each frame matched. No baseline or reference file changed.

| File | Label | Indicator | SHA-256 of PPM |
|---|---|---|---|
| before.ppm | WAIT | `#e09020` | `9c97b6607abae311fd9310fac3ab08adf3b91186923360041f6aea850f74d098` |
| after.ppm | READY | `#30c060` | `7d4c7236b9983c1dc818f0ebb15fb961762241828331b936101824bc16284b93` |

## Rendering and platform evidence

`make test`, `make test-web`, `make test-browser`, `make test-sdl` and `make test-pi` passed. These cover native software, WebAssembly parity, offline Chromium, SDL dummy/software readback and ARMv6 QEMU respectively. The four comparison binaries built for Amber8, span drawing, SDL surfaces and LVGL. Their complete final RGB buffers matched for both full and partial redraws. The timed multi-backend comparison was outside this pixel check.

`make benchmark` ran before migration, after rebuilding and for three immediate repeats. Values below are microseconds of CPU-side rendering. Repeat columns show the median of the three reported statistics. Timings exclude display submission and panel refresh.

| Workload | Before median | First post-build median | Repeat median | Before p95 | Repeat p95 |
|---|---:|---:|---:|---:|---:|
| Receiver | 27.500 | 50.334 | 27.666 | 29.667 | 31.208 |
| Text | 50.958 | 92.459 | 50.958 | 54.792 | 54.542 |
| Reference | 61.125 | 80.021 | 61.333 | 64.416 | 65.500 |

The first post-build run was slower across all three workloads. On repeat, receiver median rose 0.6% and p95 rose 5.2%. Text median was unchanged. These are local measurements with no release threshold.

The results above describe the development build. See [Phase 6.9](RELEASE.md) for the unpacked candidate checks. Physical Zero 2 W and original Zero W candidate checks remain open, along with interactive macOS and Linux desktop validation. RNET integration remains in [Phase 7](ROADMAP.md). Pi 3–5 are unverified and Windows remains best effort.

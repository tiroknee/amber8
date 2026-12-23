# Amber8 architecture findings and decisions

[D60](DECISIONS.md) moves packed sprite decoding outside the renderer for RC2. The RGB sprite payload uses three bytes per pixel plus an optional mask. The framebuffer still uses four bytes per pixel. For themed images, retain compact artwork and expand it when loading or changing the theme. The measurements below predate RC2.

Phase 5 · Evidence through the partial-update trial · December 2026

**Keep Amber8’s renderer and SDL3 for now.** On the original Pi Zero W, changing how the application waits for input cut idle CPU by about 95% without replacing the graphics backend. Updating changed regions raised Spectrum from 8 to 25 FPS at the same 25% CPU budget. Measure similar changes in the actual RNET screens before replacing the drawing engine.

The **Zero 2 W remains the primary target and has not been measured**. All Pi numbers below come from a physical **Zero W Rev 1.1**, single-core ARMv6. CPU percentages refer to one core. Rates describe work completed by software. HDMI reported 60 Hz and the user confirmed a visible picture. We have no measurement of how many distinct frames reached the panel.

## Portable application boundary

The Phase 6.8 [application guide](USING-AMBER8.md) demonstrates a host-independent screen with state-driven repainting. The same Canvas tracks separate repaint and upload batches. [Host adapters](BACKENDS.md) translate input, map the viewport and submit pixels. The [compatibility audit](COMPATIBILITY.md) records software checks separately from the physical Phase 5 results below.

The [Phase 6.8.1 Zero W regression](ZERO-W-REGRESSION.md) repeated receiver, Spectrum and Sound Rescue measurements on the updated showroom. All 14 captured images matched the Mac. The hardware findings below retain their original measurement context.

## What we kept and why

| Layer | Current decision | Reason to revisit |
|---|---|---|
| Application | Keep radio protocols and real message handling outside the UI. Use synthetic fixtures for testing. | A real workload might need different timing or scrolling behavior. |
| Drawing | Keep the portable C++17 Canvas, widgets, Amber8 Font and eight-level palette. | Another engine demonstrates lower cost or substantially easier maintenance with matching output. |
| Input | Use `--input-wait` on the dedicated Linux KMSDRM showroom. Preserve normal SDL waits elsewhere. | Device changes, background messages or keyboard tests reveal missed or delayed input. |
| Presentation | Keep SDL3 and the default OpenGL renderer on this Pi. | Sustained CPU, memory pressure, or visible frame misses justify another backend. |
| Animation | Schedule frames only during playback and skip obsolete samples. | A measured workload needs multiple simultaneous animations or lower presentation cost. |

The portable core draws a 640×360 image into 921,600 bytes. The [SDL adapter](../backends/sdl3/display.hpp) updates a texture and scales it to 1280×720. The browser uses the same drawing code through WebAssembly. SDL already uses Linux DRM/KMS on the Pi. A **direct DRM/KMS backend** would take responsibility for buffers, scaling, display modes and presentation outside SDL. That alternative has not been built or measured.

## 1. Drawing the RNET screen

The [comparison](../benchmarks/compare/README.md) used history, scrolling, simulated arrivals, keyboard navigation, icons, pixel art and theme changes. All paths shared the same menu logic, invalidation, font assets and output dimensions. The clock and showroom were stopped for the competitive trials. An earlier legacy baseline shared the core with the clock and is unsuitable for this comparison.

Three trials per case, 30 warmups, GCC 14.2 at -O2, Raspbian 13.6, Linux 6.18.65+rpt-rpi-v6, ondemand governor, 426 MiB visible RAM. Each active run completed 900 frames in 30 seconds. The table shows medians. Input timing starts at synthetic dispatch and ends with pixels in RAM.

| Headless path | Active CPU | Active RSS KiB | Input p95 ms | Uncapped full draws/s | Stripped executable bytes |
|---|---:|---:|---:|---:|---:|
| Amber8 public API | 7.47% | 3,652 | 2.47 | 560 | 67,196 |
| Amber8 with shared glyph runs | 7.02% | 3,644 | 2.33 | 599 | 67,196 |
| SDL 3.2.10 software surface | 13.61% | 6,992 | 4.70 | 272 | 67,236 |
| LVGL 9.2.2 software fills | 16.89% | 3,836 | 5.68 | 212 | 263,832 |

All 48 final captures matched within their respective workloads. Only final states were compared. The second Amber8 row isolates how the font is drawn. The SDL surface uses batched rectangles. LVGL uses a private software drawing interface, which adds maintenance risk. A full LVGL application with retained widgets, caching and automatic damage tracking could behave differently. The comparison cannot settle framework productivity.

A 140×30 indicator update took Amber8 **42 µs at p95**. That measures drawing in memory only. It gives us a reason to test partial texture uploads. It does not predict the savings on HDMI.

**Measurement corrections.** The Linux comparison's `peak_kib` values clustered near 16,270 KiB across all engines, likely reflecting the launcher. Use the sampled active RSS above. Separate Linux high-water spot checks broadly agreed with those samples. Isolated library size remains unknown because Amber8 is header-only and the stripped programs include the harness. SDL's executable also depends on dynamically loaded libraries.

## 2. Why an unchanged screen used CPU

A live trace showed SDL checking five input devices, finding no data and sleeping for 1 ms, repeatedly. There were no redraws. A [standalone SDL probe](../benchmarks/sdl-idle.c) reproduced the behavior without Amber8. One three-second wait used 12.36% CPU. Sleeping without processing input used 0.006%. Polling at 4, 8 and 16 ms used 4.62%, 2.52% and 1.36% respectively.

The [Linux input adapter](../backends/sdl3/input_wait.hpp) now asks the kernel to wake the application when an existing input device has data. SDL still reads and interprets it. The host checks other events every 50 ms, or every 16 ms if no devices are found. It refreshes the descriptor list once a second. Earlier animation deadlines shorten the wait.

| Live HDMI evidence | Original wait | Input readiness |
|---|---:|---:|
| Three paired idle checks, median | 11.97% | 0.61% |
| Approximate voluntary switches/s | 848 | 20 |
| Idle redraws, uploads and presents | 0 | 0 |

A separate 30-second service sample averaged **0.63% CPU** and 59,684 KiB RSS. The CPU target was met while keeping SDL3. The implementation relies on Linux `/proc/self/fd` and assumes SDL manages the process's input devices. Keyboard latency and unplug/replug behavior still need hardware checks. A radio message arriving on another thread may wait for the backup check. Consider an explicit wake signal if that delay matters.

## 3. Where memory and presentation time went

| Standalone SDL process | OpenGL RSS | GLES2 RSS | SDL software RSS |
|---|---:|---:|---:|
| Video initialized | 6.0 MiB | 6.0 MiB | 6.0 MiB |
| Fullscreen window created | 45.1 MiB | 45.1 MiB | 45.1 MiB |
| First frame submitted | 58.0 MiB | 56.4 MiB | 67.1 MiB |

Most of the increase occurred when opening the window. LLVM and Mesa Gallium accounted for about 40 MiB of resident mappings after presentation. The live process had about 14.5 MiB of anonymous memory. File-backed pages may be shared or reclaimed. These categories overlap and graphics allocations may exist outside process RSS. The probe reported a VC4 V3D 2.1 context even on the SDL software path. The presence of LLVM alone does not establish software rendering.

**The 16 MiB total application target was missed.** The project accepted the extra memory for now and prioritized idle CPU. Reopen this if RNET experiences memory pressure, swapping or allocation failures.

In three separate receiver navigation runs with VSync off, OpenGL submitted **39.92 frames/s** versus **9.01** for SDL software. Median OpenGL texture upload was about 17 ms, roughly one 60 Hz refresh interval. Software presentation p95 was about 100 ms. Switching to SDL software made both throughput and memory worse here. These timings may include deferred work and differ from the animation workload.

## 4. How much animation costs

The [scheduler](../include/amber8/animation.hpp) uses explicit monotonic time and deadlines measured from the start of playback. Late draws skip old samples, keeping the animation on schedule. The original [spectrum demo](../examples/showroom/spectrum.hpp) redrew and uploaded a full frame each time. Press **7** in the native showroom, use Left/Right to select the rate and Space to replay. The browser has the same demo under Spectrum.

Three HDMI runs using `--fullscreen --input-wait --animation-check` with normal VSync requested gave identical submission counts. Each 15-second sweep includes its initial and final states.

| Stage | SDL presents | Median process CPU |
|---|---:|---:|
| Initial 5 seconds including window settling | 1 | 0.77% |
| 5 FPS | 76 | 17.24% |
| 15 FPS | 226 | 39.94% |
| 30 FPS | 451 | 74.93% |
| Final 5 seconds | 0 | 0.59% |

**15 FPS is a suggested compromise for short effects.** The fixed-rate test predates adaptive mode. Native Spectrum now starts in Auto. Even 5 FPS exceeds the provisional 10% active budget during a continuous sweep. A mostly static terminal needs a realistic duty-cycle test before judging typical active CPU. The headless RNET and displayed spectrum workloads differ, so subtracting their CPU figures would give a misleading estimate of display overhead.

Animation boundary temperatures ranged from 39.5 to 41.2°C. The headless comparison sampled up to 44.4°C. Throttling flags were zero at recorded checks. Long thermal soak and power measurements remain open.

### Adaptive rate selection with a 25% CPU budget

The native [controller](../include/amber8/adaptive.hpp) starts Spectrum at 5 FPS. It measures whole-process CPU and submission cadence over at least two seconds, then adjusts future deadlines without restarting the sweep. It targets 25% of one core and caps the request at 60 FPS or the rounded reported refresh rate, whichever is lower. This is a feedback target, not a hard CPU limit. See [controls and reproduction](SHOWROOM.md#adaptive-playback-on-native-sdl3).

One fullscreen session per device, VSync enabled, three consecutive 15-second sweeps. The first learned a rate and the following two retained and refined it. Both drew the same 640×360 logical scene. Output resolution and display stacks differed.

| Device | End rate by sweep | Process CPU by sweep | Last sweep presents | Idle after |
|---|---|---|---:|---:|
| Original Zero W, KMSDRM OpenGL, 60 Hz | 7 → 8 → 8 FPS | 21.44%, 24.30%, 24.61% | 121 in 15.032 s | 0.60% |
| M1 Pro Mac, Cocoa Metal, 50 Hz | 50 → 50 → 50 FPS | 11.28%, 14.79%, 14.69% | 751 in 15.025 s | 0.13% |

The Pi used nearly the entire CPU budget. The Mac reached the display limit with CPU to spare. Neither run establishes 60 FPS on a panel. Both returned to zero idle draws, uploads and presents. The Pi reported no throttling flags at the end. These rates apply to this full-frame spectrum effect. Recalibrate for different work, displays or background load. The browser still uses manual rates. Original local logs are `build/logs/history/mac-adaptive.jsonl` and `build/logs/history/amber8.pbyZbzww/pi-adaptive.jsonl`.

### Partial Spectrum updates on the Zero W

**Use partial updates for native Spectrum.** Each frame restores the grid behind changed bars and the old and new sweep positions. Groups of eight bars limit the number of texture updates. The progress bar grows by a few pixels, and the rate label updates when needed. First and last frames, scene changes, theme changes and texture recovery use complete uploads. SDL still composes and presents the entire output. This change does not require a new graphics backend.

The same binary ran fullscreen KMSDRM OpenGL with VSync enabled at 1280×720, reported 60 Hz. Each configuration started at 5 FPS, then ran three consecutive 15-second sweeps. Order was full 25%, partial 25%, partial 50%, full 50%. The table shows the final sweep. Rates subtract the initial frame from the count and divide by actual elapsed seconds. Upload percentage compares submitted rectangle area with a full 640×360 texture per present.

| CPU budget | Updates | Final target | Presents | Submissions/s | Process CPU | Upload area/frame |
|---|---|---:|---:|---:|---:|---:|
| 25% | Full | 8 | 121 | 7.98 | 24.46% | 100% |
| 25% | Partial | 25 | 374 | 24.80 | 24.76% | 12.85% |
| 50% | Full | 19 | 286 | 18.97 | 48.11% | 100% |
| 50% | Partial | 60 | 901 | 59.86 | 43.14% | 9.15% |

At both budgets the same-budget gain was about **3.1×**. At 50% the two follow-up partial sweeps each submitted 901 frames, including both endpoints, at 43.52% and 43.14% CPU. At 25% the partial target rose from 22 to 24 to 25 FPS across the three sweeps. The older full-frame binary selected 7–8 FPS at 25% across sessions. Treat these as workload-specific observations. The synthetic noise changes every 100 ms, so at higher rates many frames change only the moving peak and progress. Other animations can have very different upload costs.

Every post-run idle check showed zero draws, uploads and presents at 0.59–0.60% CPU. Boundary temperatures ranged from 40.1 to 42.8°C, with zero throttling flags at checks. Pixel reconstruction tests covered three themes and changing rates on the Mac and Pi. SDL dummy readback also passed. Actual panel cadence, end-to-end input lag and sustained thermal behavior remain unmeasured.

The Pi test service now uses `--partial --cpu-budget 50`. The general native default remains 25%. See the [reproduction commands](SHOWROOM.md#adaptive-playback-on-native-sdl3) and the original local `build/logs/history/amber8.pbyZbzww/regions/` JSONL files, `summary.csv` and `session.log`.

## 5. Evidence from other hosts

- The [x86 cloud baseline](../benchmarks/results/cloud.json) and [virtual X11 trials](../benchmarks/results/sdl-cloud.json) established reproducible workloads. The earlier reported roughly 88% CPU reduction came from suppressing redundant redraws. The Pi input-wait experiment addresses a separate cost. These savings cannot be added.
- On an Apple M1 Pro, 16 GiB, macOS 27.2.1, Clang 21 and SDL 3.4.20, Amber8 reached 20,239 full draws/s versus 11,777 for SDL surfaces and 12,354 for LVGL. Short paced latency rankings changed on repeat. A separate Mac window used 0.65% idle CPU. The Mac did not predict the Pi's polling cost.
- Disabling floating-point contraction for the native reference harness restored frozen pixel parity on ARM Clang. Darwin reports RSS in bytes, which the benchmark now converts to KiB. The reference snapshot and baseline stayed untouched. Native, SDL dummy, WASM parity and offline browser tests passed. Unit tests cover deadline rounding, skipping, cancellation and completion.

## 6. When to change architecture

| Option | Evidence that would justify it |
|---|---|
| A. Continue independently, current choice | The small API meets RNET needs, and measured costs stay acceptable under real use. |
| B. Keep the API and replace a backend | A matched test shows a material reduction in CPU, latency or memory after accounting for maintenance and visual parity. Extend the Spectrum partial upload experiment to RNET. Evaluate direct DRM/KMS if the SDL window remains the limiting cost. |
| C. Adopt a full framework | A complete RNET screen using supported framework APIs reduces implementation and maintenance effort enough to justify the dependencies. Include focus, scrolling, accessibility needs and theme fidelity in that review. |
| D. Narrow Amber8 to graphics and widgets | Supporting multiple hosts or general application features starts consuming more effort than the product needs. |

Before changing course, repeat the same tests on the Zero 2 W. Compare one change at a time. Keep the 640×360 logical output, eight shades, font, synthetic event sequence and display settings fixed. Record full and partial updates separately. Check keyboard and message latency under load, visible cadence, missed refreshes, memory pressure and startup to first visible frame.

The remaining provisional targets need their own evidence. Headless startup was about 25 ms against a 250 ms goal. Synthetic input p95 was 2.47 ms against 16 ms. Neither includes the physical display. Ordinary C++ drawing allocations counted zero, with aligned allocations, C allocation and framework pools outside the counter. The 256 KiB library target and sustained 30 FPS on the panel are still open. A 1-bit u8g2 comparison would need a conversion strategy for eight shades. Nuklear and Dear ImGui remain untested.

## Reproduction and evidence index

See [benchmark methodology and commands](../benchmarks/compare/README.md) and the [showroom instructions](SHOWROOM.md#scheduled-playback). For a future comparison, retain the commit, board, OS, compiler, library versions, output mode, governor, background services and raw trial files. Append a dated finding here when a decision changes.

| Milestone | Revision |
|---|---|
| Mac comparison | `ace9873` |
| Original Zero W comparison | `ab4be65` |
| Standalone SDL diagnosis | `984916c` |
| Input readiness | `f556282` |
| Animation scheduler and playback | `bcc6dc9` |

Local raw evidence lives under `build/logs/history/` and is excluded from Git. The paths below identify the original checkout only. A fresh checkout retains the findings above. Copy local results before rebuilding or cleaning.

- Mac comparison in `build/logs/history/compare/results.json` and `results.csv`.
- Pi comparison in `build/logs/history/amber8.pbyZbzww/compare/`, including JSON, CSV and matching PNG captures.
- Pi HDMI runs in `build/logs/history/amber8.pbyZbzww/` under `default-*.json`, `software-*.json`, `sdl-idle.log`, `input-test/` and `animation.json`.

## 7. Sound Rescue on the original Zero W

The [native game port](../examples/rescue/README.md) exercises a scrolling panorama, physics, weather and input. It keeps the original game artwork and scoring outside the UI library. Amber8 supplies drawing, scheduling, SDL presentation and input waiting. The game uses two 640×360 canvases to identify changes in 12-row bands. When the background shifts, it submits the whole image. The spectrum demo's 60 FPS result does not generalize to this workload.

The headless pair matched the original Phosphor a2bdb4f game pixels on 30 warmup and 300 timed frames. A separate test compared 26 additional frames including all six sky and weather previews. Median drawing on the Pi took 13.27 ms in the original and 11.96 ms in Amber8. The corresponding p95 values were 13.74 and 12.24 ms. These timings exclude physics, presentation, glow and scanlines.

Two alternating pairs of full and partial trials used the 50% budget on KMSDRM HDMI. Each case included 10 seconds of learning and 10 seconds of continued adaptation. Values below average the second windows. Each trial began from a seeded, warmed Free Play scene.

| Flight | Texture policy | Submissions/s | CPU | Area per submission |
|---|---|---:|---:|---:|
| Hover | Full | 13.16 | 46.06% | 100% |
| Hover | Changed bands | 17.23 | 46.32% | 3.37% |
| Westbound | Full | 13.25 | 46.22% | 100% |
| Westbound | Changed bands | 13.45 | 46.67% | 100% |

The hover gain was about 31%. Westbound results overlapped because both policies used full uploads. The Pi showed no throttling flags at checks. One windowed Mac session reached about 50 submissions/s in both cases. The measurements exclude panel cadence and physical key response. For faster scrolling, investigate keeping the panorama resident on the GPU and moving a source rectangle, then measure compositing overhead and verify pixels before adopting that change.

Original local results live in `build/logs/history/amber8.pbyZbzww/rescue/`, `build/logs/history/rescue-pair.jsonl` and `build/logs/history/rescue-mac.jsonl`.

## 8. Building for the original Zero W on a Mac

Use the [Mac build and deployment workflow](../tools/pi/PI.md) for the existing test service. A clean parallel build of the Sound Rescue showroom at c5d7b49 took 1.93 seconds on the Mac after setup and produced a 337,684-byte ARMv6 hard-float Linux executable. This excludes the one-time system snapshot, emulation, SSH and display trial. Rebuild the snapshot after changing the target OS or libraries. The 64-bit Zero 2 W environment cannot provide the original Zero's ABI.

QEMU boots the physical Zero W's kernel with a disposable, minimal userspace. Its copied board description disables the unsupported power controller, secondary MMC and extra serial devices and routes PL011 to the test console. The checks cover SDL software rendering and two scripted flight states. Only physical tests exercise HDMI and KMSDRM. Keep QEMU timings out of performance comparisons.

The QEMU-tested SHA-256 `ee09bc1950cb8828b701cf6f58e555b6f2084864669c138bbd7c53bb5b52541f` matched the upload and the restarted service's live executable. In one fullscreen KMSDRM run at the 50% budget, the second 10-second hover window measured 17.27 submissions/s at 47.79% CPU and 3.36% upload area. Westbound flight measured 15.06 submissions/s at 46.25% CPU and 100% upload area. This single trial verifies deployment. It cannot establish a compiler speed advantage over section 7. Local logs are in `build/logs/history/pi-release/build/deploy.log` and `build/logs/history/pi-release/build/pi/qemu.log`.

## 9. Separate gameplay budget on the original Zero W

Sound Rescue now targets 85% of one core during active play, up to 60 FPS. The showroom keeps its own budget (50% on this Pi). Paused and menu states wait for input. Override gameplay with `--game-cpu-budget`.

One `make deploy-pi PI_FLIGHT=compare` comparison used the same Mac-built executable for both fullscreen KMSDRM flights, testing 50% first. Each row uses the second 10 seconds after 10 seconds of adaptation for that scene. Partial uploads were enabled throughout.

| Scene | 50% submissions/s | CPU | 85% submissions/s | CPU | Gain |
|---|---:|---:|---:|---:|---:|
| Hover | 16.66 | 47.40% | 29.54 | 80.00% | 77% |
| Westbound | 15.86 | 47.56% | 28.00 | 81.28% | 77% |

The higher budget helped even when scrolling required full uploads. These short trials measure SDL submissions, leaving panel cadence, keyboard latency and sustained thermal behavior unverified. The service restarted with the tested binary. Local log in `build/logs/history/pi-game/build/compare.log`.

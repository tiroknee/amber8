# RC4 M6 · External Sound Rescue integration

**Review scope.** The Sound Rescue checkout matched origin/main at `8c50c35b47da9e3a03e1f90d96206ac02a11a492` (RC6). Its game sources and Amber8 RC3 headers matched the M2 snapshot. The migration uses the locally staged M5 SDL3 bundle. The package revision identifies the working tree by SHA-256 `fdadc8627e157fad597d44d2edcfb689ee1effd1bab3b8b46edc3ab3b3b9e93d`. The version headers and the game version retain their released identifiers. No publication or game version bump.

Display owns video, the window, renderer, texture, scaling, redraw and recovery. The game still owns its controls, preferences, simulation, adaptive deadlines, sleep, F3 accounting and optional effects. It requests the existing 1280×720 window, proportional shrinking, nearest sampling and the original pixel density policy. Raw Shift still boosts and Shift+Tab opens scores. The host handles exposure without advancing simulation and counts only successful presentations. The game invalidates the full frame on each draw. Sparse upload gains from [M5](RC4-DISPLAY.md) do not predict its performance.

**Result.** Mean frame times fell in all ten scenes on both boards. All 9,000 Pi 3 frames met the 30 FPS budget. The Zero W went from one to six scenes averaging 30 FPS or better. Rain, lightning, fog and wet wind missed on every measured frame. Keep the display migration and consider weather drawing separately. The [M2 grouped prototype](RC4-BASELINE.md) included extra game changes and reached 68.02 ms in fog versus 82.20 ms here. M6 fog drawing alone took 68.36 ms on the Zero W.

## Method

Real external game sources, independent of the bundled Amber8 example. C++17, Apple Clang 21, -O2, 640×360 source and 1280×720 output with nearest sampling and streaming XRGB8888. Each scene runs in a fresh process with 30 warm-ups then 300 frames in the same repeating 120-frame windows used in [M2](RC4-BASELINE.md). Advance two 60 Hz steps per frame. Report medians of three trial statistics. Each time is in milliseconds. FPS is reciprocal mean time. Count all timed frames above 1/30 second. The benchmark includes event pumping, simulation, drawing, optional filtering, upload, composition and SDL presentation. VSync and adaptive pacing are off. Exclude panorama cold start and replay resets from the frame timings.

The migrated harness calls the game's submission helper with Display timing enabled. The comparison harness follows the RC6 SDL calls. The packaged game leaves detailed timing off. Frames under budget indicate available work time, without proving physical cadence, input latency or human playability.

## Physical Pi 3 HDMI

Model B Rev 1.2, ARM64 Linux 6.18.65, ondemand, 49.4–61.2 °C at sampled points, historical flags 0x50000. KMSDRM OpenGL on both paths, SDL 3.2.10 with temporary Mesa 26.2.8 libraries. Alternated RC6 and migrated plain trials. Each of the 30 paired comparisons matched the final logical frame hash on this board.

| Scene | RC3 mean | M6 mean | Time change | M6 p95 | M6 p99 | M6 FPS | Over 33.33 ms / 900 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Title | 7.88 | 7.53 | -4.4% | 7.68 | 7.91 | 132.82 | 0 |
| Clear flight | 7.67 | 7.52 | -2.0% | 7.70 | 8.01 | 132.94 | 0 |
| Rain | 12.40 | 10.76 | -13.2% | 10.98 | 11.23 | 92.91 | 0 |
| Breeze | 8.27 | 7.96 | -3.7% | 8.11 | 8.17 | 125.59 | 0 |
| Lightning | 14.63 | 12.62 | -13.8% | 14.33 | 14.53 | 79.23 | 0 |
| Fog | 19.57 | 19.39 | -0.9% | 19.64 | 19.96 | 51.57 | 0 |
| Wind | 8.54 | 8.25 | -3.4% | 8.41 | 8.57 | 121.17 | 0 |
| Wet wind | 13.19 | 11.56 | -12.3% | 11.80 | 11.93 | 86.50 | 0 |
| Gale | 9.29 | 9.02 | -3.0% | 9.18 | 10.43 | 110.91 | 0 |
| High scores | 10.46 | 8.68 | -17.1% | 8.91 | 9.08 | 115.26 | 0 |

Typical M6 costs in milliseconds. Each stage shows the median trial mean. Update includes event pumping. The median column measures total frame time at p50. The components exclude host overhead and may not add to the frame total.

| Scene | Median | Update | Draw | Upload | Compose | Present |
|---|---:|---:|---:|---:|---:|---:|
| Title | 7.53 | 0.06 | 3.47 | 3.31 | 0.02 | 0.64 |
| Clear flight | 7.52 | 0.12 | 3.55 | 3.15 | 0.02 | 0.64 |
| Rain | 10.74 | 0.12 | 6.95 | 3.00 | 0.02 | 0.65 |
| Breeze | 7.95 | 0.12 | 4.21 | 2.95 | 0.02 | 0.63 |
| Lightning | 12.15 | 0.12 | 8.79 | 3.01 | 0.02 | 0.65 |
| Fog | 19.37 | 0.13 | 15.52 | 3.05 | 0.02 | 0.66 |
| Wind | 8.24 | 0.12 | 4.46 | 2.98 | 0.02 | 0.64 |
| Wet wind | 11.55 | 0.12 | 7.75 | 2.99 | 0.02 | 0.65 |
| Gale | 8.96 | 0.12 | 5.21 | 2.98 | 0.02 | 0.64 |
| High scores | 8.64 | 0.06 | 4.88 | 3.05 | 0.02 | 0.64 |

Process CPU across these uncapped trials was about one core. Maximum recorded peak RSS was 87,520 KiB on RC6 and 87,544 KiB on M6. Median first frame including panorama generation measured 236.6 and 236.5 ms. The benchmark binaries measured 224,952 bytes for M6 on ARM64 and 249,980 on ARMv6. Fog remained the slowest workload. No game weather algorithms changed.

Both architectures used matched linker settings for the game executable comparison, including the unwind index. ARMv6 grew from 250,188 to 268,640 bytes and ARM64 from 222,976 to 243,088 bytes. Compiler static stack estimates for main fell from 13,000 to 12,632 bytes on ARMv6 and 13,264 to 12,864 on ARM64. The separate blendRows call uses 3,132 and 3,088 bytes respectively. These estimates cover individual functions only.

## Physical original Zero W HDMI

ARMv6 Linux 6.18.65, ondemand, 42.8–44.9 °C sampled. All 61 throttle samples returned zero. Plain mode, KMSDRM OpenGL ES 2, SDL 3.2.10. All 30 M6 endpoints matched the saved [M2](RC4-BASELINE.md) RC3 game on this board. These trials ran in separate sessions with different instrumentation. M2 included more drawing timers. The change includes renderer selection, blending and the host migration, so it cannot isolate any one improvement.

| Scene | RC3 mean | M6 mean | Time change | M6 p95 | M6 p99 | M6 FPS | Over 33.33 ms / 900 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Title | 36.35 | 21.92 | -39.7% | 22.19 | 24.47 | 45.61 | 5 |
| Clear flight | 32.72 | 22.17 | -32.2% | 22.61 | 26.38 | 45.10 | 4 |
| Rain | 65.07 | 35.91 | -44.8% | 36.58 | 47.11 | 27.84 | 900 |
| Breeze | 34.09 | 23.28 | -31.7% | 23.92 | 27.65 | 42.96 | 4 |
| Lightning | 77.94 | 44.50 | -42.9% | 54.07 | 59.06 | 22.47 | 900 |
| Fog | 92.48 | 82.20 | -11.1% | 86.58 | 97.10 | 12.17 | 900 |
| Wind | 35.05 | 24.37 | -30.5% | 25.16 | 33.46 | 41.04 | 49 |
| Wet wind | 68.40 | 39.28 | -42.6% | 40.20 | 50.33 | 25.46 | 900 |
| Gale | 38.20 | 27.57 | -27.8% | 29.81 | 37.66 | 36.27 | 59 |
| High scores | 57.46 | 28.82 | -49.8% | 29.60 | 37.31 | 34.70 | 17 |

3,738 of 9,000 measured M6 frames exceeded 33.33 ms, compared with 8,072 on RC3. SSH progress checks overlapped several runs on this single-core board, including the trials accounting for 44 of 49 wind misses and 46 of 59 gale misses. All samples are retained. Background work may have affected tail times. Median CPU was 98.3% of one core. The largest recorded process peak was 63,728 KiB, versus 66,860 KiB on RC3. The median first frame took 665.3 ms. The migrated game passed a first-frame smoke check. A separate 24-frame Old School rain check verified submission only. The original RC6 process was relaunched in plain mode and verified by executable hash and DRM handle.

Typical M6 costs in milliseconds. Each stage shows the median trial mean. Update includes event pumping. The median column measures total frame time at p50. The components exclude host overhead and may not add to the frame total.

| Scene | Median | Update | Draw | Upload | Compose | Present |
|---|---:|---:|---:|---:|---:|---:|
| Title | 21.77 | 0.11 | 9.55 | 11.02 | 0.04 | 1.08 |
| Clear flight | 22.11 | 0.24 | 9.63 | 11.04 | 0.04 | 1.09 |
| Rain | 35.56 | 0.25 | 23.40 | 11.04 | 0.04 | 1.12 |
| Breeze | 23.07 | 0.24 | 10.85 | 10.99 | 0.04 | 1.08 |
| Lightning | 41.37 | 0.25 | 31.76 | 11.06 | 0.04 | 1.30 |
| Fog | 81.58 | 0.25 | 68.36 | 11.15 | 0.04 | 2.30 |
| Wind | 24.17 | 0.25 | 11.80 | 11.09 | 0.04 | 1.09 |
| Wet wind | 39.04 | 0.24 | 26.82 | 10.98 | 0.04 | 1.10 |
| Gale | 26.84 | 0.25 | 14.76 | 11.28 | 0.04 | 1.11 |
| High scores | 28.52 | 0.11 | 16.41 | 11.10 | 0.04 | 1.10 |

## Mac and regression evidence

Apple M1 Pro, SDL 3.4.20 dummy/software. Paired mean milliseconds for plain and Old School with the same scene timing. All endpoints matched within each mode. The plain versus Old School difference includes filtering and any mode-specific drawing.

| Scene | RC3 plain | M6 plain | RC3 Old School | M6 Old School |
|---|---:|---:|---:|---:|
| Title | 0.696 | 0.651 | 1.688 | 1.621 |
| Clear flight | 0.680 | 0.658 | 1.654 | 1.576 |
| Rain | 0.982 | 0.849 | 1.958 | 1.756 |
| Breeze | 0.704 | 0.698 | 1.661 | 1.630 |
| Lightning | 1.143 | 0.940 | 2.045 | 1.877 |
| Fog | 1.257 | 1.231 | 2.172 | 2.181 |
| Wind | 0.737 | 0.704 | 1.668 | 1.659 |
| Wet wind | 1.044 | 0.884 | 1.964 | 1.838 |
| Gale | 0.757 | 0.779 | 1.723 | 1.734 |
| High scores | 0.889 | 0.731 | 1.788 | 1.640 |

Gale appeared slower in the first comparison. Six further paired trials per setting reversed that change (3.4% faster plain, 1.3% faster Old School). Old School fog remained close at +0.2%. The native game executable grew from 259,712 to 266,688 bytes. Peak RSS maxima went from 22,240 to 22,272 KiB plain and 23,088 to 23,104 KiB filtered.

- All 57 game PPM fixtures matched. A separate byte comparison covered 1,200 logical frames per mode. The SDL software readback compared 60 frames at 1280×720 and another 60 across 1024×768, 320×180 and 801×601. Read the complete output on both paths after drawing to include letterbox bars. SDL logical presentation initially clipped the baseline readback.
- Host tests cover key releases, Shift, scores, F3 and repeat, focus pause, Old School, exposure, minimization, restore, fullscreen, shrinking, counting presentations and simulation under a missed deadline. Native sanitizer checks passed for the host. Pi 3 dummy tests exercised the final ARM64 game and controls.
- Local universal Mac and Windows x64 archives plus both Debian packages built and verified in an isolated directory. The Mac build ran its dummy smoke checks. Windows checks covered architecture, dependencies and archive contents. No Windows or Intel Mac playtest. Physical fullscreen changes and high-DPI moves were not exercised.
- Keep game sources, binary artifacts and raw logs local. The ignored evidence directory is `build/logs/m6/`. It includes the frozen origin copy, working copy, local SDK, harnesses, raw samples and summaries. Original Sound Rescue profile files remain unchanged. Verify the local evidence with `shasum -a 256 -c evidence.sha256` from that directory.

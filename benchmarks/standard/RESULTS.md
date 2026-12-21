# Raspberry Pi Zero W Rev 1.1 · Headless and HDMI

Linux 6.18.65+rpt-rpi-v6 armv6l · Apple clang version 21.0.0 (clang-2100.4.1.1) · kmsdrm / opengl · 1280 × 720 at 60 Hz

Final canvas hashes matched for all 15 cases ending on the same simulation tick. Skipped frames left 2 cases at different ticks.

## What the display costs

In this [standard suite](README.md), a 640 × 360 full-frame terminal upload took 17.72 ms on average at 30 FPS. The three measured display calls together took 20.45 ms of a 33.33 ms frame interval. The dashboard uploaded just 11.8% of the texture per frame on average. At 60 FPS it submitted all 600 frames, eight late. The full-frame terminal managed 37.31 submissions per second at that target.

The HDMI process used about 54–56 MiB more peak resident memory. In the rainy game both paths approached one full core. The lower HDMI CPU figure at a target of 30 FPS came with 39% fewer completed frames.

These are single physical runs with the showroom stopped, headless first. Both builds used C++17, `-O2` and `-ffp-contract=off`. Fixed targets used ten seconds each with VSync on for HDMI. The software timed through the return of SDL presentation. Distinct frames reaching the panel and input latency remain unmeasured. Neither pass reported throttling at the start or end.

## Change when enabling HDMI

CPU change is in percentage points of one core. Peak memory change is in MiB. Rates count draws or SDL submissions per second. Max runs disable VSync.

| Scene | Target | Draws/s | Submissions/s | CPU change | Peak MiB change |
| --- | ---: | ---: | ---: | ---: | ---: |
| Idle | — | 0.00 | 0.00 | +0.00 | +55.56 |
| Terminal | 15 | 15.00 | 15.00 | +31.30 | +55.47 |
| Terminal | 30 | 30.00 | 30.00 | +58.24 | +55.46 |
| Terminal | 60 | 60.00 | 37.31 | +69.11 | +55.48 |
| Terminal | Max | 263.73 | 38.43 | -1.90 | +55.62 |
| Dashboard | 15 | 15.00 | 15.00 | +17.17 | +55.73 |
| Dashboard | 30 | 30.00 | 30.00 | +24.81 | +55.64 |
| Dashboard | 60 | 60.00 | 60.00 | +36.41 | +55.70 |
| Dashboard | Max | 2043.00 | 140.16 | -4.16 | +55.81 |
| Animation | 15 | 15.00 | 15.00 | +30.51 | +55.71 |
| Animation | 30 | 30.00 | 30.00 | +57.31 | +55.65 |
| Animation | 60 | 60.00 | 35.55 | +60.06 | +55.59 |
| Animation | Max | 192.99 | 36.50 | -0.87 | +55.79 |
| Game | 15 | 15.00 | 14.29 | +31.84 | +53.69 |
| Game | 30 | 23.18 | 14.22 | -3.54 | +53.64 |
| Game | 60 | 23.11 | 14.28 | -3.19 | +53.77 |
| Game | Max | 23.19 | 14.42 | -2.34 | +53.74 |

## Mean time per SDL submission

Upload area is the percentage of the texture sent per frame. The times below include blocking inside SDL calls.

| Scene | Target | Upload area | Upload ms | Compose ms | Present ms | Total ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Terminal | 15 | 100.0% | 18.98 | 0.07 | 4.01 | 23.06 |
| Terminal | 30 | 100.0% | 17.72 | 0.06 | 2.66 | 20.45 |
| Terminal | 60 | 100.0% | 17.71 | 0.07 | 2.71 | 20.48 |
| Terminal | Max | 100.0% | 17.22 | 0.07 | 1.96 | 19.25 |
| Dashboard | 15 | 16.7% | 8.44 | 0.07 | 4.47 | 12.98 |
| Dashboard | 30 | 11.8% | 5.52 | 0.07 | 3.07 | 8.67 |
| Dashboard | 60 | 9.1% | 3.91 | 0.06 | 10.50 | 14.47 |
| Dashboard | Max | 9.1% | 4.28 | 0.06 | 1.81 | 6.16 |
| Animation | 15 | 100.0% | 19.06 | 0.06 | 4.06 | 23.18 |
| Animation | 30 | 100.0% | 17.70 | 0.06 | 2.59 | 20.36 |
| Animation | 60 | 100.0% | 17.70 | 0.07 | 2.70 | 20.47 |
| Animation | Max | 100.0% | 17.32 | 0.06 | 1.97 | 19.35 |
| Game | 15 | 100.0% | 18.19 | 0.06 | 3.84 | 22.09 |
| Game | 30 | 100.0% | 17.93 | 0.07 | 3.96 | 21.96 |
| Game | 60 | 100.0% | 17.90 | 0.06 | 3.87 | 21.83 |
| Game | Max | 100.0% | 18.01 | 0.06 | 3.44 | 21.51 |

## Headless

CPU governor `ondemand`. Temperature rose from 35.8 °C to 38.5 °C.

| Scene | Target | Rate | CPU | Peak MiB | p95 ms | Late | Skipped |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Idle | — | 0.00 | 0.003% | 3.69 | — | — | — |
| Terminal | 15 | 15.00 | 7.190% | 3.69 | 4.963 | 0 | 0 |
| Terminal | 30 | 30.00 | 13.970% | 3.69 | 4.923 | 0 | 0 |
| Terminal | 60 | 60.00 | 26.801% | 3.69 | 4.517 | 0 | 0 |
| Terminal | Max | 263.73 | 99.629% | 3.59 | 3.918 | — | — |
| Dashboard | 15 | 15.00 | 1.844% | 3.56 | 1.483 | 0 | 0 |
| Dashboard | 30 | 30.00 | 2.773% | 3.56 | 1.385 | 0 | 0 |
| Dashboard | 60 | 60.00 | 4.588% | 3.56 | 1.389 | 0 | 0 |
| Dashboard | Max | 2043.00 | 99.083% | 3.46 | 0.998 | — | — |
| Animation | 15 | 15.00 | 9.984% | 3.52 | 7.059 | 0 | 0 |
| Animation | 30 | 30.00 | 18.503% | 3.52 | 6.320 | 0 | 0 |
| Animation | 60 | 60.00 | 36.413% | 3.52 | 6.291 | 0 | 0 |
| Animation | Max | 192.99 | 99.275% | 3.45 | 5.313 | — | — |
| Game | 15 | 15.00 | 64.310% | 11.32 | 43.341 | 0 | 0 |
| Game | 30 | 23.18 | 99.024% | 11.32 | 45.374 | 232 | 68 |
| Game | 60 | 23.11 | 99.014% | 11.32 | 45.207 | 232 | 368 |
| Game | Max | 23.19 | 98.982% | 11.32 | 45.156 | — | — |

Executable size 250,084 bytes · SHA-256 `e76594e260acf3688f6a166bab32523a0a9e8a5a8f3f6cafba0ae7356ac5d243`

## Fullscreen HDMI

CPU governor `ondemand`. Temperature rose from 37.9 °C to 43.3 °C.

| Scene | Target | Rate | CPU | Peak MiB | p95 ms | Late | Skipped |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Idle | — | 0.00 | 0.002% | 59.25 | — | — | — |
| Terminal | 15 | 15.00 | 38.495% | 59.16 | 32.316 | 0 | 0 |
| Terminal | 30 | 30.00 | 72.208% | 59.15 | 26.437 | 2 | 0 |
| Terminal | 60 | 37.31 | 95.915% | 59.17 | 28.391 | 374 | 226 |
| Terminal | Max | 38.43 | 97.734% | 59.21 | 26.986 | — | — |
| Dashboard | 15 | 15.00 | 19.017% | 59.29 | 20.446 | 0 | 0 |
| Dashboard | 30 | 30.00 | 27.586% | 59.20 | 15.222 | 0 | 0 |
| Dashboard | 60 | 60.00 | 40.996% | 59.27 | 15.723 | 8 | 0 |
| Dashboard | Max | 140.16 | 94.921% | 59.27 | 12.616 | — | — |
| Animation | 15 | 15.00 | 40.489% | 59.22 | 34.318 | 0 | 0 |
| Animation | 30 | 30.00 | 75.816% | 59.16 | 26.568 | 1 | 0 |
| Animation | 60 | 35.55 | 96.477% | 59.10 | 28.898 | 356 | 244 |
| Animation | Max | 36.50 | 98.408% | 59.24 | 28.005 | — | — |
| Game | 15 | 14.29 | 96.150% | 65.01 | 72.044 | 143 | 7 |
| Game | 30 | 14.22 | 95.481% | 64.96 | 74.927 | 143 | 157 |
| Game | 60 | 14.28 | 95.826% | 65.09 | 73.301 | 143 | 457 |
| Game | Max | 14.42 | 96.644% | 65.05 | 71.591 | — | — |

Executable size 262,584 bytes · SHA-256 `c9f397db6006528597fa0179354ba276185faec64efc93830e92663e5939f725`

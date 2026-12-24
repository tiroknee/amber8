# RC4 M5 · Automatic SDL3 presentation

**M5 approved.** [Display and input](BACKENDS.md#sdl3-display) implement the [approved contract](RC4-API.md) in the optional SDL3 bundle. The [external Sound Rescue migration](RC4-RESCUE.md) passed review. The [M7 review](RC4-VALIDATION.md) approved graduation. The six-argument constructor still delegates renderer selection to SDL.

## Pi 3 HDMI comparison

The [repeatable Pi 3 protocol](../benchmarks/standard/README.md#repeatable-pi-3-hdmi-comparison) now has a second target, `make benchmark-pi3-auto`. The original `make benchmark-pi3-hdmi` retains manual submission. Neither updates reference data. The new target uses DisplayOptions and automatic Canvas presentation with timing enabled. The three stage timers now cover Display calls internally. Compare total frame times across paths since the manual stopwatch also includes the caller's upload loop.

Physical Pi 3 Model B Rev 1.2, ARM64 Linux 6.18.65, ondemand governor, SDL 3.2.10, Mesa 26.2.8, Apple Clang 21 cross-build, C++17 with -O2 and FP contraction off. KMSDRM OpenGL, XRGB8888 streaming, nearest sampling, 640×360 logical, 1280×720 output, reported 60 Hz. Sampled 48.9–54.8 °C. Historical flags remained 0x50000 with no active flags at sample points. Three rounds passed without retries. Active workloads use VSync off, 30 warm-up frames and 300 timed frames. Each statistic is the median of three trial statistics in milliseconds. Negative time differences are faster.

| Scene | RC3 manual mean | M4 manual mean | M5 auto mean | vs M4 | M5 p95 | M5 p99 |
|---|---:|---:|---:|---:|---:|---:|
| Terminal | 6.626 | 6.605 | 6.628 | +0.3% | 6.776 | 6.872 |
| Dashboard | 3.158 | 3.171 | 3.169 | −0.1% | 3.473 | 3.714 |
| Sprites | 6.768 | 6.755 | 6.745 | −0.1% | 6.907 | 7.040 |
| Bundled rescue scene | 14.853 | 13.191 | 13.251 | +0.5% | 13.522 | 13.736 |
| Translucent overlay | 8.097 | 7.250 | 7.248 | <0.1% faster | 7.456 | 7.616 |

All six source hashes matched RC3. The dashboard uploaded 9.300% instead of 9.277% after merging. All other active scenes used full frames. The static terminal slept for ten seconds with zero measured uploads or presentations and 0.0012% CPU. This tests a sleeping process. The application remains responsible for event-loop efficiency.

The bundled rescue scene and overlay used 10.8% and 10.5% less time than RC3, respectively. The improvements were already present in [M4](PERFORMANCE.md#pi-3-hdmi-release-comparison). Differences from M4 are small and based on separate runs. These timings cannot establish panel cadence or external game performance. The hardware run preceded a move-assignment lifetime fix and additional startup validation. The final code was cross-built and tested on the Pi 3 software driver.

## Choosing uploads

Use a bounded plan over at most 16 clipped rectangles. Merge a pair if its enclosing area costs no more than two uploads. Use a full upload when the combined cost reaches that of a full frame. A complete source image supplies merged gaps. The Effects buffer starts with a complete filter pass and retains unchanged pixels. Source changes, manual uploads and reset force complete refreshes.

The internal estimates charge each upload the equivalent of 32 pixels on ordinary hosts and 1,024 on KMSDRM. These conservative heuristics favor contiguous regions and small gaps. [M4](RC4-RENDERER.md) measured much higher call overhead with fragmented KMSDRM updates. The tests below evaluate the policy, without claiming an optimal crossover.

Run `make benchmark-uploads` for the dummy software comparison. Three trials rotate mode order, warm up for 30 frames and measure 300 per case. Each row compares 16 manual updates, automatic presentation and a forced full upload at 1280×720. The harness checks every final scaled RGB pixel against the source. Timings below are **upload microseconds per frame** with instrumentation enabled.

| Pattern | Auto calls | Auto pixels | Mac manual | Mac auto | Mac full | Pi 3 manual | Pi 3 auto | Pi 3 full |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 8×8 blocks with one-column gaps | 1 | 1,144 | 0.79 | 0.16 | 23.74 | 18.52 | 6.21 | 841.62 |
| Scattered 8×8 blocks | 16 | 1,024 | 0.82 | 0.80 | 24.11 | 17.74 | 17.50 | 849.48 |
| Contiguous 64×22 tiles | 1 | 22,528 | 3.06 | 2.63 | 23.76 | 78.75 | 62.90 | 834.91 |
| Full-width 22-row bands | 1 | 225,280 | 22.85 | 22.70 | 22.51 | 813.98 | 807.37 | 824.93 |

The Pi 3 dummy run sampled 50.5–56.9 °C with unchanged historical flags. For small gaps, its total time moved from 8.632 to 8.628 ms. Mac bands took 0.509 ms automatically versus 0.499 ms manually and 0.495 ms for full submission. The upload stage itself was nearly tied. A single near-full case does not justify forcing more full uploads across platforms.

## Verification and limits

- Native and SDL software checks cover reference counting, construction failure, concurrent windows, both Effects include orders and a separate translation unit without Effects. Readbacks cover glow neighbors, merged gaps, source switches, manual invalidation, exposure and reset. The synthetic event tests include fractional mapping, bars, input cancellation, fullscreen, minimization, restore and device loss.
- Fault injection covers zero output, failure after a successful partial upload, persistent and transient presentation failure, writes during a callback and no timing clock calls by Display when disabled. Native address and undefined behavior sanitizers passed.
- Isolated Core and SDL3 consumer checks used temporary local archives. Release packaging from a clean revision remains separate. ARMv6 and ARM64 cross-builds, the existing Zero QEMU smoke test, Pi 3 software tests and Node WASM parity passed.
- Physical Zero W and Zero 2 W were not rerun. Desktop window-manager transitions, physical high-DPI changes, forced hardware loss, interactive Windows and browser validation remain outside this measurement. No changes to external game code.
- Local samples are under `build/logs/m5/`, `build/benchmarks/uploads.raw` and `build/logs/pi3-hdmi/`. No performance thresholds or baseline refresh.

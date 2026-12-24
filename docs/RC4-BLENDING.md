# RC4 M3 · Translucent Canvas fills

**Review result.** The working implementation uses three pre-shifted 256-entry tables for translucent fills covering at least 2,048 visible pixels. The threshold is internal. Callers continue using `clear` and `rect` normally. Smaller fills retain scalar blending. Opaque fills use the existing integer stores. No SDL, event-loop, weather, API or asset changes are involved.

## Integrated Canvas measurements

The synthetic 640×302 band matches the size of the Sound Rescue weather tint. Measurements include Canvas dispatch, table construction and drawing. Values are milliseconds per fill, using the median of three trial statistics. RC3 and M3 used the same benchmark source with their respective headers. No uploads, presentation, pacing or simulation are timed.

| Target | RC3 median | M3 median | Speedup | RC3 p95 | M3 p95 | M3 p99 |
|---|---:|---:|---:|---:|---:|---:|
| Original Zero W, ARMv6 | 23.734 | 7.870 | 3.02× | 24.226 | 8.332 | 8.569 |
| Pi 3 Model B, ARM64 | 2.871 | 1.364 | 2.11× | 2.934 | 1.423 | 1.462 |
| M1 Pro, native | 0.228 | 0.100 | 2.28× | 0.242 | 0.105 | 0.115 |
| M1 Pro, WASM in Node | 0.524 | 0.207 | 2.54× | 0.589 | 0.226 | 0.257 |

On the Zero W the single fill saves about 15.86 ms. The [M2 grouped prototype](RC4-BASELINE.md) also changed the renderer, texture and game algorithms. Do not attribute its frame rates to M3. In particular, the game's 4×4 fog cells stay on the scalar path.

## Choosing the cutoff

Isolated kernels use identical inputs and vary their order. The table variants use the same channel arithmetic and include construction on every call. The byte variant shifts during application. The word variant pre-shifts when constructing the table. The isolated scalar loop can compile differently from Canvas, so the integrated RC3 path above is the comparison for adoption.

| Target | Isolated scalar | 768-byte tables | 3,072-byte tables |
|---|---:|---:|---:|
| Zero W | 24.806 ms | 8.858 ms | 7.875 ms |
| Pi 3 | 6.412 ms | 2.508 ms | 1.362 ms |
| M1 Pro | 0.326 ms | 0.126 ms | 0.097 ms |
| WASM | 0.540 ms | 0.208 ms | 0.196 ms |

At 256 pixels table construction was more expensive on all four targets. At 512 pixels the word kernel beat RC3 on Zero W and WASM but lost on Mac and Pi 3. At 1,024 pixels Pi 3 was still close to even (15.16 versus 15.10 µs). At 2,048 pixels both tested layouts improved on every target. Use this conservative shared cutoff without platform detection in portable headers. Each call measures the rectangle after clipping. Individual shape or text spans are evaluated separately.

| Layout at 2,048 pixels | Zero W RC3 → M3 | Pi 3 RC3 → M3 | Mac RC3 → M3 | WASM RC3 → M3 |
|---|---:|---:|---:|---:|
| 64×32, pitch 80 | 204 → 77 µs | 30.26 → 22.08 µs | 2.38 → 1.42 µs | 5.63 → 3.04 µs |
| 4×512, pitch 16 | 270 → 145 µs | 33.44 → 25.99 µs | 2.42 → 1.58 µs | 5.83 → 3.17 µs |

Small-fill overhead is measurable in some runs. For 4×4 varied pixels the initial RC3 → M3 medians were 1.703 → 1.719 µs on Zero W and 340 → 343 ns on Pi 3. Repeated alternating Mac and WASM runs measured 24.08 → 24.09 ns and 54.69 → 55.34 ns respectively. The first post-change Mac receiver benchmark moved from 27.92 to 47.50 µs while the untouched reference text workload also slowed. A follow-up with 12 alternating pairs measured 27.15 → 27.25 µs for receiver, 51.46 → 52.35 µs for Amber8 text and 61.40 → 61.42 µs for reference text. The large receiver slowdown did not repeat. Retain the small text delta for future comparisons.

## Memory and correctness

The helper uses 3,072 bytes of local table storage. Clang's static stack reports for the helper were 3,132 bytes on ARMv6, 3,088 on ARM64 and 3,168 on Mac. The calling fill function retained its previous 80, 96 and 80 bytes respectively. These are per-function estimates. Applications with tight thread stacks should account for caller frames as well. No persistent storage or drawing allocations were added. The cross-built showroom grew by 692 bytes on ARMv6 and 704 bytes on ARM64. The benchmark WASM grew by 423 bytes. The board runner's child RSS high-water values include launcher effects and cannot resolve a 3 KiB stack change.

The existing blend function computes all three channel mappings for each gray input. The application loop masks each channel, including the red index when borrowed raw pixels have high bits set. Existing clipping, row stride and damage tracking run before dispatch. Tests cover all 256×256 channel pairs at eight opacities, rounding boundaries, oversized nested views, padding, threshold edges, zero and opaque fills, successive passes, dirty bounds and allocation behavior.

- All 1,200 Mac Sound Rescue frames reproduced the archived RC3 stream digest. Both physical Pis compared each of 1,200 complete CPU frames byte-for-byte against their own RC3 build. The original Zero W game process resumed after each isolated trial. The Pi 3 stayed headless.
- RC3 Mac graphics output matched the M3 Mac, WASM and both Pi graphics fixtures. Native tests, reference benchmarks before and after, standalone consumers, standard replay, SDL software checks, ARMv6 QEMU and native/WASM parity passed.
- The Zero W throttle readings were zero. Pi 3 retained its M2 power-history flag of `0x50000`. No Windows, live HDMI, panel cadence or input latency result is claimed here.

## Experiments retained outside Canvas

On Zero W, reusing the last equal color reduced a uniform 4×4 kernel from 1.67 to 0.44 µs, but increased varied 4×4 time from 1.69 to 1.83 µs. Keep the scalar path for these small blocks. Two successive byte-table passes took 17.78 ms versus 8.89 ms for one combined traversal that rounded both steps independently. This assumes identical bounds and no intervening operations. Immediate Canvas calls expose pixels between draws, so no automatic fusion or public multi-pass API was added.

## Reproduction

Run `make benchmark-blend` for native measurements. The target writes `build/benchmarks/blend.csv` and `blend-canvas.csv`, then prints mean, median, p95 and p99 in nanoseconds per fill. Compile [the harness](../benchmarks/blend.cpp) with C++17 and `-O2` against the selected headers. Run without arguments for isolated kernels and with `canvas` for the integrated path. Use the same invocations under Node for the Emscripten build. Run `python3 -B benchmarks/blend.py KERNEL.csv CANVAS.csv` for each configuration.

Each case runs three trials with 30 warm-ups and 300 measured samples. Reset the varied synthetic RGB or flat field outside timing. Batch small rectangles on distinct rows to amortize the clock, alternating .29 and .48 opacity. Compare both patterns and untouched padding with scalar output, then check sampled hashes. The separate composition experiment uses a second .37 blend. Raw local evidence is under `build/logs/rc4-m3/`, including CSV files, stack reports, replay logs and paired runs. Do not refresh the reference or baseline directories.

# RC4 M2 · RC3 rendering baseline

**Scope.** The production headers and display host are unchanged. The new [sampling mode](../benchmarks/standard/README.md#repeated-uncapped-trials-for-rc4) measures RC3 drawing. Compare future builds using the same harness, target and frame sequence. These numbers describe uncapped work, not panel refresh or input latency.

## Preserved inputs

- Amber8 `v1.0.0-rc.3` at `1ac72fbfaf69d5369cbc33219c866d0fdf6d3dc8`. The clean tag supplied the native, web, packaging and cross-build checks. The working tree's renderer and headers matched the tag.
- Sound Rescue `b5b81c8f77955b9b8b4b7576cdc0b6403a08a569` plus the local RC6 worktree changes, including vendored Amber8 RC3. Preserve the patch and vendor tree alongside the commit.
- The local evidence directory is `build/logs/rc4-m2/`. Verify with `shasum -a 256 -c snapshot.sha256` there. It covers the RC3 source archive, both revisions, statuses and patches, prior benchmark and Zero W logs, and the external profile archive. The archived profile includes variants, parity harness, saved digests, raw logs, cross-build scripts and binaries. Archived file bytes were compared with the originals before any rebuild. Keep game inputs local and outside Amber8 distributions.
- Extract each archive into its own empty directory. Never run the profile compile helper against preserved variants. It overwrites the selected main source. For each of base and group compile `build/profile/parity.cpp` with `-std=c++17 -O2`, the variant include directory first and the RC3 include directory second. Hash stdout. Use the matching snapshot and a new results directory when replaying.

## Standard workloads

Three independent processes per active scene and configuration. Warm up for 30 draws, initialize tick zero and sample 300 draws at 640×360. Each column is the median of three trial statistics. Time is milliseconds per frame. RSS is the median process peak in KiB. CPU was approximately one core uncapped. The built-in game workload differs from the ten external scenes below.

| Host and path | Scene | Mean | Median | p95 | p99 | RSS |
|---|---|---:|---:|---:|---:|---:|
| Mac headless | Terminal | 0.0562 | 0.0557 | 0.0585 | 0.0707 | 2688 |
| Mac headless | Dashboard | 0.0056 | 0.0042 | 0.0130 | 0.0134 | 2672 |
| Mac headless | Animation | 0.0931 | 0.0925 | 0.0972 | 0.1060 | 2640 |
| Mac headless | Game | 0.7403 | 0.7328 | 0.7838 | 0.8088 | 10672 |
| Mac SDL dummy/software | Terminal | 0.1287 | 0.1270 | 0.1383 | 0.1468 | 14496 |
| Mac SDL dummy/software | Dashboard | 0.0555 | 0.0525 | 0.0702 | 0.0759 | 14480 |
| Mac SDL dummy/software | Animation | 0.1628 | 0.1619 | 0.1677 | 0.1841 | 14464 |
| Mac SDL dummy/software | Game | 0.8409 | 0.8330 | 0.8833 | 0.9473 | 21584 |
| Pi 3 ARM64 headless | Terminal | 0.7601 | 0.7561 | 0.8063 | 0.8342 | 4108 |
| Pi 3 ARM64 headless | Dashboard | 0.0810 | 0.0621 | 0.1743 | 0.2193 | 3852 |
| Pi 3 ARM64 headless | Animation | 1.1405 | 1.1339 | 1.1996 | 1.2304 | 3844 |
| Pi 3 ARM64 headless | Game | 9.5245 | 9.5129 | 9.6080 | 9.6997 | 11716 |
| Zero W headless | Terminal | 3.8828 | 3.8090 | 4.1480 | 4.3470 | 13712 |
| Zero W headless | Dashboard | 0.4999 | 0.3950 | 0.9990 | 1.0760 | 13712 |
| Zero W headless | Animation | 4.8350 | 4.7804 | 5.1089 | 5.7159 | 13712 |
| Zero W headless | Game | 43.6524 | 43.2770 | 45.2135 | 52.7914 | 13712 |
| Zero W HDMI | Terminal | 26.3730 | 26.1057 | 27.4397 | 30.8567 | 60592 |
| Zero W HDMI | Dashboard | 7.3316 | 6.2984 | 13.1009 | 14.4479 | 60716 |
| Zero W HDMI | Animation | 27.1598 | 27.0737 | 27.9367 | 34.2626 | 60572 |
| Zero W HDMI | Game | 69.5883 | 69.3808 | 70.4173 | 75.7062 | 66604 |

All 60 final CPU hashes matched across configurations at tick 300 for their respective scenes. Raw Mac trials and summaries are in `standard/`. ARM64 data is in `arm64.raw` and `arm64-summary.json`. Mac SDL used 640×360 dummy output, software rendering and VSync off. The dashboard uploaded 9.277% on average. The other workloads uploaded full frames.

- Apple M1 Pro, Darwin 27.2.0, Apple Clang 21, SDL 3.4.20. Mac headless and dummy executables measured 217,992 and 238,592 bytes. Separate ten-second v1 trials at 15/30/60 FPS recorded one late game frame at 60 and no skipped slots. See `rc3/build/benchmarks/standard/suite.json` for the full 17-case matrix.
- Physical Raspberry Pi 3 Model B Rev 1.2, AArch64 Linux 6.18.65, ondemand governor, 39.2–40.8°C. The throttle register stayed at `0x50000` throughout sampling. Retain this power-history caveat when comparing runs. The cross-built suite measured 220,888 bytes. Both standard builds used C++17, `-O2 -DNATIVE_TEXT -ffp-contract=off`. The separate SDL dummy/software smoke test passed on the board.
- Physical Zero W Rev 1.1, ARMv6 Linux 6.18.65, ondemand governor. Standard binaries were 251,856 bytes headless and 264,140 bytes with KMSDRM/OpenGL at 1280×720, 60 Hz reported, VSync off. Full uploads took 17.38–18.01 ms across scene medians. The dashboard averaged 9.28% uploaded and took 4.41 ms for uploads. The game already averaged 43.65 ms headless. All headless peak RSS readings were exactly 13,712 KiB, so treat that as a possible launcher measurement floor. See [earlier RC3 hardware checks](ZERO-W-REGRESSION.md#rc3-hardware-recheck) separately.

## External Sound Rescue replay

The two rebuilt Mac streams each contained 1,200 logical frames. Both SHA-256 digests matched the saved value `c81f8130b235c081d0cf88874df4df27500a2da1676437c9a201517682e999a5`. The 24-frame run used one warm-up and two 60 Hz ticks per frame. All ten baseline and grouped final hashes matched within each platform. Nine matched across the Mac and historical Zero W. The title showed CMD+Q on Mac and CTRL+Q on ARM. A focused ARMv6 QEMU probe reproduced the hardware title digest. Only rows 315–321 differed. Changing only the hint in a disposable Mac control reproduced all 360 ARM row hashes. Preserve platform-correct labels.

The historical runner assigns the title a negative flight index and assumes a short run. Extending it continuously can enter a different demo and index outside the rotation. Discard the initial exploratory long run. The accepted local harness `external-fixed.py` leaves the title index at its default and repeats the parity harness's 120-frame scene window after 30 warm-ups. It measures 120 + 120 + 60 frames, restoring UI state outside individual frame timers. Results in `external-fixed/` include raw times, stage means, CPU, peak RSS, executable sizes and compiler stack reports. Each entry below is the median of three trial means in milliseconds.

| Scene | RC3 Mac | Grouped Mac |
|---|---:|---:|
| Title | 0.8201 | 0.9510 |
| Clear | 0.7939 | 0.9636 |
| Rain | 1.1503 | 1.1648 |
| Breeze | 0.8128 | 0.9811 |
| Lightning | 1.3184 | 1.2525 |
| Fog | 1.4562 | 1.5165 |
| Wind | 0.8290 | 1.0017 |
| Wet wind | 1.2036 | 1.2229 |
| Gale | 0.8740 | 1.0459 |
| Scores | 1.0294 | 1.0393 |

Both Mac variants used SDL dummy/software at 1280×720, including the grouped texture changes. This comparison cannot establish GLES2 performance. The grouped build was slower in nine scenes. Isolate format conversion, upload and drawing in M3/M4 before choosing defaults. The Mac compiler reported 16 versus 3,136 bytes of static stack for the box function. This measures one function, not peak thread stack. Test the smaller table separately.

## Physical Zero W · Sound Rescue

**Six of ten prototype scenes averaged at least 30 FPS.** Rain, lightning, fog and wet wind exceeded 33.33 ms on every measured frame. Their mean frame times need to fall by about 3.0, 9.4, 34.7 and 6.6 ms respectively. High scores averaged 33.25 FPS but exceeded budget on 22 of 900 frames.

Each variant used the same 640×360 content, 1280×720 KMSDRM output and disabled VSync. Use the short one-warm-up, 24-frame replay only for historical comparison. The table uses the longer repeated 120-frame windows described above, three fresh processes per variant and scene, 30 warm-ups and 300 measured draws per process. The order alternated by scene and trial. FPS is the reciprocal of mean frame time in seconds. Columns show medians of trial statistics. Times are milliseconds. The last column counts all prototype frames above budget across the three trials.

| Scene | RC3 FPS | Mean | p95 | p99 | Prototype FPS | Mean | p95 | p99 | Over / 900 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Title | 27.51 | 36.35 | 37.33 | 42.49 | 44.35 | 22.55 | 23.41 | 26.87 | 1 |
| Clear flight | 30.56 | 32.72 | 33.71 | 36.42 | 44.57 | 22.44 | 23.17 | 26.26 | 0 |
| Rain | 15.37 | 65.07 | 68.94 | 75.34 | 27.50 | 36.36 | 38.37 | 43.49 | 900 |
| Breeze | 29.34 | 34.09 | 36.06 | 40.11 | 42.49 | 23.54 | 24.59 | 28.03 | 1 |
| Lightning | 12.83 | 77.94 | 98.09 | 102.52 | 23.38 | 42.76 | 45.52 | 51.22 | 900 |
| Fog | 10.81 | 92.48 | 96.16 | 105.01 | 14.70 | 68.02 | 71.31 | 76.71 | 900 |
| Wind | 28.53 | 35.05 | 36.21 | 39.07 | 40.77 | 24.53 | 25.27 | 31.37 | 7 |
| Wet wind | 14.62 | 68.40 | 72.41 | 76.91 | 25.06 | 39.90 | 41.79 | 48.26 | 900 |
| Gale | 26.18 | 38.20 | 40.30 | 45.61 | 36.52 | 27.38 | 28.47 | 33.32 | 8 |
| High scores | 17.40 | 57.46 | 59.73 | 65.10 | 33.25 | 30.07 | 31.10 | 35.85 | 22 |

The 24-frame lightning replay measured 10.3 versus 22.8 FPS. The longer window includes more time outside the flash. Use matching windows when assessing changes.

- **Costs.** Median upload fell from 17.6 to 11.1 ms across the 30 process means per variant. The separate clear, render and present stage fell from 2.85 to 1.20 ms. Rain tint fell from 24.0 to 7.9 ms. The grouped fog grid still took 29.9 ms and its remaining weather work took 14.2 ms. That alone exceeds the frame budget. These runs combined GLES2, texture, blending and game changes. They do not isolate any one optimization.
- **Resources.** Uncapped median CPU was approximately 97% and 98% of one core respectively. Median process peak RSS was 66,756 and 63,676 KiB. Instrumented ARMv6 binaries were 234,296 and 236,284 bytes. Static stack for the box function grew from 72 to 3,184 bytes. Compare both proposed table sizes before adopting a path.
- **Parity.** Both short runs reproduced all ten corresponding historical hashes. All six long-run final CPU hashes per scene agreed. The only Mac difference was the expected platform-specific title. These checks cover endpoints. They do not verify every HDMI pixel, refresh cadence or input latency.
- **Restoration.** The supervisor completed 24 standard runs, two historical replays and 60 longer game runs. All 38 throttle checks returned zero. Sampled temperatures ranged from 42.8 to 45.5°C. Sound Rescue resumed in plain mode with the original executable hash. The process still held the display device about 20 minutes later.
- **Evidence.** Under the local evidence directory, see `physical/raw/`, `physical/standard.json` and `physical/external.json`. Verify from `physical/raw/` with `shasum -a 256 -c results.sha256`. From `physical/` run `python3 -B report.py` to reproduce summaries and check endpoints. Retain raw files locally.

## Physical Pi 3 · Headless Sound Rescue

The ARM64 Pi 3 Model B stayed disconnected from HDMI. Three independent trials per configuration used the same 30 warm-ups and 300 measured draws per scene as the longer Zero W runs. CPU-only trials include simulation and rendering at 640×360 with no SDL presentation. Dummy trials add the SDL software renderer at 1280×720 with VSync off. Each entry is the median of three mean frame times in milliseconds.

| Scene | CPU only RC3 | CPU only grouped | SDL software RC3 | SDL software grouped |
|---|---:|---:|---:|---:|
| Title | 2.61 | 2.00 | 11.91 | 14.64 |
| Clear flight | 2.34 | 2.08 | 11.70 | 14.76 |
| Rain | 7.09 | 5.32 | 16.45 | 18.01 |
| Breeze | 2.91 | 2.61 | 12.25 | 15.31 |
| Lightning | 9.28 | 6.76 | 18.63 | 19.43 |
| Fog | 13.91 | 12.48 | 23.32 | 25.33 |
| Wind | 3.15 | 2.87 | 12.51 | 15.58 |
| Wet wind | 7.85 | 6.10 | 17.19 | 18.81 |
| Gale | 3.86 | 3.58 | 13.23 | 16.30 |
| High scores | 5.09 | 3.29 | 14.39 | 15.94 |

The grouped prototype reduced CPU-only time in all ten scenes. Its SDL software totals increased in every scene. The median clear, render and present stage rose from 8.5 to 11.8 ms, while uploads stayed around 0.8 ms. The test changed several settings together. Isolate texture settings in M4 before choosing ARM64 defaults. No Pi 3 HDMI, GPU, GLES2 or physical refresh conclusion follows from dummy output.

All 120 final CPU hashes matched the corresponding Zero W scene endpoints. All 36,000 measured frame times were within 33.33 ms. The 12 additional standard headless trials also reproduced the previous hashes. The SDL dummy readback and input smoke test passed. Sampled temperatures were 42.4–54.8°C and the throttle register remained at `0x50000`. Retain the earlier power-history caveat.

Uncapped runs consumed approximately one CPU core. Median peak RSS was 16,356 versus 16,360 KiB headless and 22,560 versus 22,558 KiB with dummy output. Instrumented binaries were 205,568 and 208,216 bytes. Compiler-reported stack for the box function grew from 80 to 3,152 bytes. Local evidence is under `pi3/` in the M2 evidence directory. Verify `raw/results.sha256` from `raw/` and run `python3 -B report.py` from `pi3/` to reproduce the summaries.

## Verification and limits

Native tests, short benchmarks, standalone package consumers, standard replay and accounting, SDL software readbacks, native/WASM parity, offline Chromium and ARMv6 QEMU showroom checks passed. The ARMv6 showroom hash matched the earlier hardware build. Windows, interactive desktop presentation, end-to-end input latency and panel cadence remain unverified in this run. Adaptive gameplay and effects checks remain part of M6–M7. No renderer policy or performance threshold was selected.

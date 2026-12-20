# Phase 5 • RNET comparison

## Reproduce

Use a clean checkout with C++17, a C compiler, Make, binutils or Xcode tools, Python 3.9+, curl, tar, and SDL3 development files. The recorded Mac configuration uses SDL **3.4.20** (zlib license, dynamically linked). Use that release to reproduce it. The build accepts other installed SDL3 versions for board compatibility. Check results.json and flag any mismatch. Homebrew works without pkg-config on Apple Silicon. LVGL **9.2.2** (MIT) downloads into build/ only, with a checked SHA-256 and original LICENCE.txt. No external code enters include/. Amber8 and the font retain their MIT attribution and Phosphor a2bdb4f provenance.

    make test && make benchmark
    make test-sdl
    make benchmark-compare && make report
    # Longer comparison or an offline Amber8-only run
    DURATION=60 TRIALS=5 make benchmark-compare
    make benchmark-compare ENGINES="amber spans"

Each comparison overwrites build/benchmarks/compare. Keep a copy before rerunning. The Markdown report, JSON, CSV and lossless PNGs live there. Rebuild from a fresh worktree after changing compilers, flags or SDL. For web tests use Emscripten 4.0.15, Node, Python Playwright and Chromium on PATH, then run `make test-web && make test-browser`.

## What each trial measures

One process per case, compiler -O2, 640×360 XRGB software output, 30 warmups after first paint. The order rotates between three trials. Final RGB bytes must match across engines and repeats for each mode. This catches final-state divergence, not transient errors. The simulated terminal contains no network code. It advances history every 15 events, scrolls every 10, switches between amber and ice every 45, and injects left/right key actions. All paths share the Amber8 menu, palette, invalidation and 5×7 assets.

* **amber** calls the public Canvas text API. **spans** uses the same Canvas with a shared glyph decoder emitting horizontal runs. This control isolates text layout and rasterization cost.
* **sdl** uses raw SDL3 CPU surfaces and one batch of rectangles per label. SDL supplies no matching built-in bitmap text. A cached atlas or texture renderer could change this result.
* **lvgl** uses the same runs and LVGL's synchronous software fill unit, 32-bit color, default configuration, static linkage and dead stripping. The private draw-unit interface adds upgrade risk. This is a backend experiment. Retained LVGL widgets, native text caching and automatic damage tracking require separate evaluation.
* **u8g2** deferred because its monochrome buffer would lose the eight levels or require a conversion layer. Nuklear and Dear ImGui are deferred until full UI stacks are in scope.

Idle polls a clean model at 30 Hz. Active requests full repaints at 30 Hz for three seconds. Full drives 300 uncapped interactive draws. Partial updates only the 140×30 signal and battery region 300 times. FPS counts completed loop frames including instrumentation and pacing. Scheduler overshoot can put a 90-frame trial just below 30 FPS. Idle suppression is common application policy, so zero redraws cannot distinguish engines.

Process CPU includes model, drawing, timing and polling. Draw CPU brackets paint with getrusage and includes instrumentation. Peak uses approximately 100 ms intervals or a short uncapped run, including the final fragment for uncapped modes. Sub-millisecond runs can exceed 100% from timer granularity. Linux system busy includes other processes and excludes idle and iowait. Temperature and cumulative throttling flags are sampled at boundaries where available. Null means unavailable. Startup includes spawn, loader, first frame and pipe notification. Input starts at synthetic dispatch after wake. Render percentiles use nearest rank, median averages the middle pair. C++ new/new[] counts exclude aligned overloads, malloc and framework pools. RSS includes shared mappings. Stripped executables include the harness. Header-only Amber8 has no standalone library. Dynamic file totals exclude hidden system caches and do not measure incremental memory.

## Physical Pi workflow

Use a verified SSH configuration alias with key authentication. For a new host compare its SSH host key fingerprint against the local console before trusting it. Keep all credentials in SSH configuration outside Git.

    PI=my-pi PROBE_ONLY=1 make benchmark-pi
    PI=my-pi DURATION=30 make benchmark-pi

The probe reads board identity, OS, RAM, tools, DRM modes and available status utilities. Deployment requires a clean tracked tree, sends only committed HEAD into a fresh private home subdirectory, runs native baselines first and retrieves results into a unique local build directory. No sudo, package installs, service stops or changes to the running display. Allow room for a fresh checkout, the 68 MiB LVGL archive and extracted build per run. A missing SDL or failed LVGL setup is logged. Keep original Zero and Zero 2 W results separate by model and architecture.

For presentation, from an available local graphical session run `make benchmark-sdl` and `./build/native/showroom --idle-check`. Save separate results with default settings and with SDL_RENDER_DRIVER=software and SDL_FRAMEBUFFER_ACCELERATION=0. On an available KMS console use SDL_VIDEO_DRIVER=kmsdrm and --fullscreen. Record actual renderer and refresh, repeat after thermal soak, and check missed refreshes with presentation timestamps. The showroom measures receiver submission, a different workload. Panel cadence, key-to-photon delay and power need external evidence. Never infer these from headless results.

## Interim decision • Mac only

Recorded at ace9873 on Apple M1 Pro, 16 GiB, macOS 27.2.1, Apple Clang 21.0.0. Medians across three runs per case. Active CPU and synthetic input latency are from 30 Hz trials. Full rates are uncapped. Peak RSS is the maximum across cases.

| Path | Idle core % | Active core % | Active input p95 ms | Full frames/s | Peak KiB | Stripped executable bytes |
|---|---:|---:|---:|---:|---:|---:|
| Amber8 | 0.146 | 0.755 | 0.509 | 20,239 | 2,640 | 52,208 |
| Amber8 shared runs | 0.133 | 0.776 | 0.395 | 17,542 | 2,624 | 35,584 |
| SDL 3.4.20 | 0.155 | 0.960 | 0.635 | 11,777 | 8,688 | 36,192 |
| LVGL 9.2.2 | 0.148 | 1.111 | 0.776 | 12,354 | 2,800 | 256,256 |

All 48 final captures matched within each mode. SDL also links a 2,522,016-byte dylib. The Amber8 headless harness fell below the proposed CPU, RAM, startup and synthetic input limits. It recorded zero idle draws and zero ordinary drawing new calls. Active delivery was 90 frames in just over three seconds (29.97 FPS). Sustained 30 FPS, complete heap coverage and the isolated 256 KiB UI budget remain unproven. Keep the provisional targets until board measurements are available.

A separate Cocoa receiver run reported a 50 Hz display. With VSync off, Metal submitted 312 frames/s and software 326 frames/s. Present p95 was 8.58 and 7.41 ms respectively. Cocoa rejected disabled framebuffer acceleration, so software used the default framebuffer. The default window's three-second idle check consumed 0.652% of one core with zero draws, uploads or presents. These single trials cannot rank display paths or establish panel refresh.

**Provisional choice A.** Keep the current API and renderer through Pi validation. The public path required only a Canvas and its text call, and led full redraw throughput in both local runs. An exploratory run placed LVGL ahead on paced p95, and the repeat reversed that result. Short paced runs are too variable to justify switching. Option B adds a private LVGL adapter and build dependency with no clear win here. Evaluate C with a retained widget implementation if its development savings could offset integration cost. Revisit D if RNET remains the only consumer and general-purpose widget maintenance grows. Avoid optimizing until a real board baseline is recorded.

## Physical Zero W • Rev 1.1, ARMv6

Revision ab4be65, Raspbian 13.6, kernel 6.18.65+rpt-rpi-v6, GCC 14.2.0, ondemand governor, 426 MiB OS-visible memory, SDL 3.2.10, LVGL 9.2.2. This is the original single-core Zero W. Zero 2 W remains open. Native and dummy SDL tests passed. The initial legacy benchmark shared CPU with the clock. The clock and its timer were disabled before the competitive suite. The showroom was stopped for those trials.

All 48 comparisons passed final-frame checks. Each active trial completed 900 frames in 30 seconds. Trial medians follow, using process RSS near the end of active runs.

| Backend | Idle CPU % | Active CPU % | Active RSS KiB | Synthetic input p95 ms | Full frames/s |
|---|---:|---:|---:|---:|---:|
| Amber8 | 0.508 | 7.473 | 3652 | 2.471 | 559.9 |
| Amber8 shared runs | 0.487 | 7.020 | 3644 | 2.333 | 598.7 |
| SDL surface | 0.526 | 13.611 | 6992 | 4.698 | 271.6 |
| LVGL software | 0.543 | 16.888 | 3836 | 5.682 | 211.8 |

The JSON peak_kib field at this revision is unreliable on Linux. All processes reported roughly 16,270 KiB via getrusage, consistent with launcher memory carried through exec. Independent /proc/PID/status VmHWM samples two seconds into separate three-second runs were 3636, 3628, 6996 and 3804 KiB respectively. These spot checks cannot establish the full-run peak. Maximum sampled competitive temperature was 44.4°C. All throttling samples were zero.

### Connected HDMI

Three runs per renderer on KMSDRM at 1280×720, reported 60 Hz, VSync off for the receiver benchmark. Each run used 30 warmups and 300 samples. Idle used separate three-second timed waits. No idle draws, uploads or presents occurred.

| SDL renderer | Median pipeline frames/s | Median idle CPU % | Worst peak KiB | Present p95 ms |
|---|---:|---:|---:|---:|
| OpenGL | 39.92 | 11.81 | 60660 | 2.44 |
| Software | 9.01 | 11.87 | 67780 | 99.77 |

Keep Amber8 for now (A). The headless results favor it for this specific RNET workload. The displayed application exceeds both the 1% idle and 16 MiB targets. Investigate event polling, loaded libraries and buffer costs before changing the drawing engine. The OpenGL upload alone took about 17 ms per frame. Neither physical FPS nor acceleration, physical input latency, power, or unattended reboot was verified. The interactive showroom uses its normal VSync request. The startup service runs the showroom, leaving the benchmark suite on demand.

### Why the original Zero W exceeded the display targets

The user confirmed visible HDMI output. A short live trace of the idle showroom showed a zero-timeout poll, five unsuccessful reads (EAGAIN), then a 1 ms sleep, repeated inside SDL_WaitEvent. The untraced process switched voluntarily about 855 times/s. No redraws were needed.

The standalone Linux probe in benchmarks/sdl-idle.c uses SDL alone. Run on a free KMS console with the same SDL3 build, without touching input during sampling. Each interval lasts three seconds. The optional wait argument runs just the SDL wait case. The optional memory argument exits after setup. The sleep control ignores all input.

    mkdir -p build/benchmarks
    cc -O2 benchmarks/sdl-idle.c $(pkg-config --cflags --libs sdl3) -o build/benchmarks/sdl-idle
    SDL_VIDEO_DRIVER=kmsdrm build/benchmarks/sdl-idle
    SDL_VIDEO_DRIVER=kmsdrm SDL_RENDER_DRIVER=opengles2 build/benchmarks/sdl-idle wait
    SDL_VIDEO_DRIVER=kmsdrm SDL_RENDER_DRIVER=software build/benchmarks/sdl-idle wait

| OpenGL idle strategy | One core | Voluntary switches/s |
|---|---:|---:|
| SDL_WaitEventTimeout, one call, zero events | 12.36% | 824 |
| Sleep only | 0.006% | 0.3 |
| Poll then delay 16 ms | 1.36% | 62 |
| Poll then delay 8 ms | 2.52% | 121 |
| Poll then delay 4 ms | 4.62% | 235 |
| Repeat SDL wait | 12.25% | 831 |

These CPU samples exclude tracing. Longer delays trade latency for CPU. Even 16 ms misses the idle target. Test blocking on input readiness with an explicit wake path for application updates and device changes before adopting a polling interval.

| Process RSS (KiB) | OpenGL | GLES2 | Software |
|---|---:|---:|---:|
| Before SDL_Init | 4272 | 4268 | 4272 |
| Video initialized | 6156 | 6152 | 6156 |
| Fullscreen KMS window | 46148 | 46144 | 46148 |
| Renderer | 57448 | 54340 | 57760 |
| Streaming texture | 57500 | 54448 | 58664 |
| First frame submitted | 59432 | 57704 | 68756 |

The OpenGL window already mapped 30,952 KiB resident LLVM and 4,272 KiB Gallium. After presentation Gallium reached 9,688 KiB. Library RSS includes file-backed and anonymous pages and cannot be added to anonymous memory totals. The live showroom had 59,712 KiB RSS, 57,200 KiB PSS and 14,836 KiB anonymous. Graphics allocations outside the process may be missing. All three paths reported a current VC4 V3D 2.1 GL context, including SDL software with default framebuffer settings. Loading LLVM alone does not imply software rasterization. For a lower-memory comparison, test direct DRM/KMS scanout of the same framebuffer without creating an SDL graphics window. Check plane scaling, input handling and presentation on hardware before selecting a replacement.

### Linux input wait trial

Keep the KMSDRM window and rendering path. Pass `--input-wait` to the interactive showroom or `--idle-check`. Linux poll waits for readiness on the process's open /dev/input descriptors. SDL still reads and translates events. The host rescans /proc/self/fd once per second and pumps SDL at least every 50 ms for other event sources, or every 16 ms without descriptors. Hotplugged devices can experience the backup interval before discovery. This assumes a dedicated process with SDL managing input. Other video drivers retain normal SDL waits. Omit the flag for the original behavior.

Three alternating fullscreen 3 s checks on the original Zero W gave median CPU of 11.969% with SDL waits and 0.606% with readiness waits. All reported zero draws, uploads and presents. The live service with the flag averaged 0.633% over 30 s and 19.86 voluntary switches/s, versus about 848 switches/s before. RSS remained 59,684 KiB. A separate trace confirmed poll monitored all five input descriptors. Physical input latency and unplug/replug behavior remain unverified.

### Scheduled spectrum playback on the original Zero W

Three fullscreen KMSDRM runs with SDL3 3.2.10 and `--input-wait --animation-check` on 1280×720 HDMI. Each row gives median process CPU as a percentage of one core. Counts agreed across all runs.

| Stage | Median elapsed | SDL presents | CPU |
|---|---:|---:|---:|
| Receiver settling | 5.000 s | 1 | 0.77% |
| 5 FPS | 15.035 s | 76 | 17.24% |
| 15 FPS | 15.027 s | 226 | 39.94% |
| 30 FPS | 15.025 s | 451 | 74.93% |
| Completed spectrum | 5.000 s | 0 | 0.59% |

Each scan includes the initial and final frames. Counts matched the schedule, but do not verify panel cadence. Boundary temperatures ranged from 39.5 to 41.2°C and throttling flags remained zero at each end check. Even 5 FPS exceeds 10% CPU during continuous full-screen animation. Use 15 FPS for short sweeps where the application needs CPU headroom and measure partial texture updates separately before assuming savings.

# Phase 5 • RNET comparison

## Reproduce

Use a clean checkout with C++17, a C compiler, Make, binutils or Xcode tools, Python 3.9+, curl, tar, and SDL3 development files. The recorded Mac configuration uses SDL **3.4.20** (zlib license, dynamically linked). Use that release to reproduce it. The build accepts other installed SDL3 versions for board compatibility. Check results.json and flag any mismatch. Homebrew works without pkg-config on Apple Silicon. LVGL **9.2.2** (MIT) downloads into build/ only, with a checked SHA-256 and original LICENCE.txt. No external code enters include/. Amber8 and the font retain their MIT attribution and Phosphor a2bdb4f provenance.

    make test && make benchmark
    make test-sdl
    make benchmark-compare && make report
    # Longer comparison or an offline Amber8-only run
    DURATION=60 TRIALS=5 make benchmark-compare
    make benchmark-compare ENGINES="amber spans"

Each comparison overwrites build/compare. Keep a copy before rerunning. The Markdown report, JSON, CSV and lossless PNGs live there. Rebuild from a fresh worktree after changing compilers, flags or SDL. For web tests use Emscripten 4.0.15, Node, Python Playwright and Chromium on PATH, then run `make test-web && make test-browser`.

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

For presentation, from an available local graphical session run `make benchmark-sdl` and `./build/showroom --idle-check`. Save separate results with default settings and with SDL_RENDER_DRIVER=software and SDL_FRAMEBUFFER_ACCELERATION=0. On an available KMS console use SDL_VIDEO_DRIVER=kmsdrm and --fullscreen. Record actual renderer and refresh, repeat after thermal soak, and check missed refreshes with presentation timestamps. The showroom measures receiver submission, a different workload. Panel cadence, key-to-photon delay and power need external evidence. Never infer these from headless results.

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

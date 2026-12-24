# RC4 M4 · SDL3 renderer trials

The existing Display constructor continues to delegate renderer selection to SDL. The [planned Display interface](RC4-API.md#renderer-policy-and-diagnostics) remains in M5. Only the internal selector and test programs exercise Automatic in M4.

## Findings for review

- Prefer GLES2 for Automatic on the original Zero W Rev 1.1 under KMSDRM. In the 720p test it saved 6.27 ms per full submission (29.5%) and 2.85 ms for sixteen rectangles. OpenGL won by 0.62 ms for a single rectangle. Fullscreen 1080p showed the same tradeoff. These two partial patterns cannot identify a general upload threshold.
- Keep streaming XRGB8888, nearest sampling and blending disabled. In the Pi 3 software control, switching to ARGB alone raised presentation from 8.48 to 11.72 ms, reproducing the [M2 software slowdown](RC4-BASELINE.md#physical-pi-3--headless-sound-rescue). Changing access alone moved full submission by 0.024 ms. The software result is specific to that path.
- Keep SDL selection on the Pi 3 for general use. Under KMSDRM, GLES2 reduced full submission by 0.84 ms (15.0%) and CPU use from 99.1% to 48.9% of one core. Both partial cases took 0.23–0.31 ms longer. A full-redraw game is a good candidate for explicit GLES2 testing in M5. This board alone cannot justify an ARM64-wide preference.
- Keep SDL selection for macOS. The hidden Metal window spent 7.50 ms in presentation while hidden OpenGL returned much sooner at higher CPU use. Neither run measured visible output.

## Submission time

Streaming XRGB8888 with blending off. Upload, compose, present, total, p95, p99, CPU percentage and peak KiB refer to the full frame. The last two columns show total time for the smaller area, submitted as one or sixteen rectangles.

| Target | Upload | Compose | Present | Total | p95 | p99 | CPU % | KiB | One | Sixteen |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Zero W 720p GL | 19.166 | 0.068 | 2.044 | 21.279 | 22.682 | 28.828 | 96.1 | 67092 | 4.941 | 10.333 |
| Zero W 720p GLES2 | 13.820 | 0.071 | 1.111 | 15.009 | 15.857 | 20.801 | 81.4 | 65732 | 5.559 | 7.481 |
| Zero W 1080p GL | 19.255 | 0.065 | 2.175 | 21.497 | 24.128 | 33.769 | 94.7 | 67116 | 4.957 | 10.232 |
| Zero W 1080p GLES2 | 13.820 | 0.074 | 1.146 | 14.993 | 16.017 | 22.328 | 81.1 | 65672 | 5.507 | 7.499 |
| Pi 3 720p GL | 4.952 | 0.025 | 0.625 | 5.602 | 5.952 | 6.445 | 99.1 | 88472 | 2.943 | 2.938 |
| Pi 3 720p GLES2 | 4.293 | 0.025 | 0.446 | 4.764 | 4.831 | 4.979 | 48.9 | 85876 | 3.176 | 3.243 |
| Pi 3 dummy software | 0.806 | 0.012 | 8.483 | 9.301 | 9.459 | 9.548 | 100.0 | 21696 | 8.590 | 8.620 |
| Mac hidden Metal | 0.728 | 0.009 | 7.504 | 8.243 | 9.222 | 9.556 | 23.2 | 110160 | 8.235 | 8.250 |
| Mac hidden GL | 0.271 | 0.001 | 0.349 | 0.621 | 1.396 | 3.688 | 65.4 | 108080 | 0.381 | 0.425 |
| Mac dummy software | 0.025 | 0.000 | 0.481 | 0.506 | 0.550 | 0.599 | 99.6 | 23248 | 0.483 | 0.488 |

## Full-frame texture controls

Total milliseconds. X and A denote XRGB8888 and ARGB8888. The last pair uses opaque streaming ARGB8888 for both tests.

| Target | X stream | X static | A stream | A static | Opaque off | Opaque on |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Zero W 720p GL | 21.279 | 21.238 | 21.360 | 21.252 | 21.194 | 21.280 |
| Zero W 720p GLES2 | 15.009 | 14.889 | 14.956 | 15.006 | 14.940 | 15.260 |
| Zero W 1080p GL | 21.497 | 21.123 | 21.253 | 21.328 | 21.264 | 21.308 |
| Zero W 1080p GLES2 | 14.993 | 14.982 | 17.188 | 14.934 | 14.942 | 15.310 |
| Pi 3 720p GL | 5.602 | 5.606 | 5.583 | 5.601 | 5.572 | 5.572 |
| Pi 3 720p GLES2 | 4.764 | 4.737 | 4.747 | 4.815 | 4.764 | 5.124 |
| Pi 3 dummy software | 9.301 | 9.325 | 12.619 | 12.609 | 12.615 | 31.833 |
| Mac hidden Metal | 8.243 | 8.258 | 8.246 | 8.253 | 8.247 | 8.237 |
| Mac hidden GL | 0.621 | 0.657 | 0.681 | 0.693 | 0.664 | 0.670 |
| Mac dummy software | 0.506 | 0.504 | 0.672 | 0.668 | 0.666 | 1.982 |

## Selection and failure checks

The selector matches both the KMSDRM driver and the exact device-tree model. Unknown models, unavailable identification and other video drivers delegate to SDL. If the preferred renderer or texture setup throws, Automatic releases the failed resources and retries SDL selection once. Explicit choices require the requested name and propagate failure.

Tests inject the preferred-path failure and check retry count and fallback reporting. The dummy driver also exercises real unavailable GL and GLES2 requests followed by a successful explicit software request on the same window. No physical driver failure was induced.

## Test environment

Apple M1 Pro, macOS 27.2.1, SDL 3.4.20, Cocoa reporting 120 Hz, 1280×720 hidden output. SDL selected Metal by default. The two software controls used 1280×720 dummy output. C++17 with Apple Clang 21 and `-O2`, including both cross-builds. The Pi trials used Linux 6.18.65, SDL 3.2.10 and the ondemand governor.

- Zero W Rev 1.1, ARMv6, KMSDRM reporting 60 Hz. Sampled 43.3–48.2°C and `0x0` throttling. The 720p selector test chose GLES2 without fallback. Legacy selected OpenGL. Sound Rescue was stopped during measurements and relaunched with its original executable and arguments. The relaunch check verified the binary digest and DRM handle.
- Pi 3 Model B Rev 1.2, ARM64. KMSDRM reported 1280×720 at 60 Hz. Both Automatic and legacy selected OpenGL. The headless software control sampled 42.9–52.6°C and HDMI sampled 48.3–58.0°C. Historical throttle flags stayed at `0x50000` throughout both runs. No active flags were observed at sample points.

The initial Pi 3 headless runtime lacked EGL and the VC4 driver. The successful HDMI run used Mesa 26.2.8 from temporary extracted Raspberry Pi OS packages with private library, GBM, DRI and EGL vendor paths. No system installation. The initial failure also exposed missing exception unwinding in the direct ARM64 LLD link. Adding `--eh-frame-hdr` restored catch handling. The ARM64 smoke target now includes the injected fallback case. Only the successful matrix is included above.

Native, standalone consumer, SDL dummy, sanitizer, WASM parity, Zero QEMU and physical ARM64 smoke tests passed. No browser or Zero 2 W display run, forced physical device loss, paced game trial or panel measurement was performed in M4.

## Method

Each trial uses one fresh process, a 640×360 synthetic image, nearest sampling, VSync verified off, 30 warm-up frames and 300 measurements per case. Alternate driver order and rotate texture order. Report milliseconds as the median of three trial means. For tails take the median of three nearest-rank percentiles. Individual stage medians need not sum to the total.

- Time SDL_UpdateTexture, composition (output size, clear and scaled draw), then SDL_RenderPresent. Deferred work may appear in a later call. Exclude event pumping, pixel changes and validation from stage timings. CPU covers the whole measured loop. Process peak RSS includes earlier cases and can include readback buffers.
- Compare streaming and static XRGB8888 and ARGB8888 with blending disabled and zero high bytes. The single rectangle covers 256×88 pixels at (37,53), or 9.78% of the image. The sixteen 64×22 updates tile exactly that area with identical pitch. Each updated region changes on every frame.
- For the separate blending control use identical fully opaque ARGB8888 inputs with blending off and on. Enabling alpha blending on normal Canvas pixels would hide the image.
- Check the actual renderer, texture format, access, blend and scale. After each case compare every RGB pixel in the SDL render target to the source including untouched pixels and any bars. Recreate the texture, upload the full image and check again. This exercises manual recreation. Device-loss event handling remains in M5.

These are uncapped submission costs. They exclude game simulation and drawing. Readback occurs before presentation and cannot verify panel cadence, tearing or input latency. Do not combine these timings with [M3 fills](RC4-BLENDING.md) to predict game FPS.

## Reproduction

Run `make test-sdl test-renderer` for selection and software smoke tests. For timed runs use a free display on the target and a fresh output directory per configuration. Build `build/benchmarks/renderer` with the target SDL3 headers and libraries. Trial zero is a short correctness check only.

```sh
set -e
out=build/renderer-kms
mkdir -p "$out"
export SDL_VIDEO_DRIVER=kmsdrm
unset SDL_RENDER_DRIVER
bench=build/benchmarks/renderer
"$bench" default 0 > "$out/default-0.raw"
for t in 1 2 3; do
    drivers="opengl opengles2"
    if [ "$t" = 2 ]; then drivers="opengles2 opengl"; fi
    for driver in $drivers; do
        "$bench" "$driver" "$t" > "$out/$driver-$t.raw"
    done
done
python3 -B benchmarks/renderer.py "$out" opengl opengles2
```

Append `fullscreen` to each benchmark invocation for fullscreen high DPI or `hidden` for a hidden desktop window. Use Cocoa with Metal and OpenGL on macOS or dummy with software alone for the CPU control. Pass the same lowercase driver names to the analyzer. It checks all 14 cases, sample counts, driver and output consistency, prints stage and tail statistics and writes per-trial results to `summary.json`. Local evidence lives under `build/logs/rc4-m4/`.

# Amber8 standard benchmark v1

Use this suite to estimate how much CPU time and memory your application might need on a particular machine. Pick the scene closest to your project, then check the frame deadlines and CPU cost at your intended rate. A 30 FPS application gets 33.33 ms per frame for **all** its work, including display and application logic.

## Run it

Use the [Zero W cross-build setup](../../tools/pi/PI.md) and the active Amber8 showroom service. Make sends a temporary ARMv6 binary over SSH, verifies its SHA-256 and removes it on exit. Export `PI_HOST` with the board’s SSH destination. Set `PI_KEY` only to select a specific identity file.

| Command | What runs on the original Raspberry Pi Zero W | File under `build/benchmarks/standard/` |
| --- | --- | --- |
| `make benchmark-pair-zero` | Headless first, then fullscreen HDMI | `zero.quiet.json` and `hdmi.json` |
| `make benchmark-display-zero` | Fullscreen HDMI only | `hdmi.json` |
| `make benchmark-standard-zero` | Headless with existing services left running | `zero.json` |

The paired target also writes `build/benchmarks/standard/comparison.md`. Use `python3 -B benchmarks/standard/compare.py` to rebuild that report from the two JSON files.

The first two commands require an HDMI display. The benchmark takes exclusive control of the display by stopping the showroom for each pass. During the paired run the display goes blank for the headless pass and switches between scenes during the HDMI pass. The runner restarts the showroom and checks the running executable against the original hash after each pass. No keyboard is needed. Keep the SSH connection open and allow about eight minutes for both passes.

For a local headless run use `make benchmark-standard` with Make, Python 3 and a C++17 compiler. This writes `suite.json` without using SDL. Keep other work quiet and repeat close comparisons. Rebuild after changing compiler flags. The short `make benchmark` reference checks remain separate.

## Display path

The SDL3 host uploads the canvas's dirty rectangles to a streaming texture, clears the output, scales the texture to the viewport and calls `SDL_RenderPresent`. A complete repaint uploads the whole frame. The spectrum dashboard usually uploads a fraction. A fixed-rate trial requests VSync and the uncapped test disables it. The runner records the actual driver, renderer, resolution, refresh and VSync setting.

The additional JSON fields give the mean uploaded area and mean wall time per frame in upload, composition and presentation calls. These can include driver work and waiting for refresh. Deferred GPU work may appear in a later call. The total timed interval includes changed-region tracking and submission. In headless mode, no host consumes pending regions. The difference represents the cost of enabling this display path for the workload.

## Fixed workloads

Each case starts in a fresh process with one 640 × 360 canvas. Active scenes warm up for 30 draws, reset, then run a scripted ten seconds at 15, 30 and 60 FPS in separate trials. An additional uncapped trial draws all 600 simulation ticks as quickly as possible. Input advances at 60 ticks per simulated second, including when an expired slot is skipped.

| Scene | Work per frame |
| --- | --- |
| Idle | Draw the terminal once, then block for ten seconds with no events or redraws. This is the cost of a sleeping process with the frame resident. |
| Terminal | Repaint nine messages, scroll history, change signal strength, move menu focus and switch palettes using the comparison scene and native text. |
| Dashboard | Update the changed bars and cursor of the showroom spectrum sweep, including the progress bar and rate label. |
| Animation | Clear the screen and redraw 48 moving, overlapping masked star sprites at 3× scale. |
| Game | Fly west in Sound Rescue Free Play with rain, seed 1984, after 950 ms of takeoff and two seconds of westward flight. Include simulation and scenery drawing. |

## Read the results

- **FPS** counts headless draws or completed SDL submissions divided by elapsed wall time, including pacing waits. Uncapped rates describe throughput only. Idle has no rate target.
- **CPU** is process CPU time as a percentage of one logical core during the trial. **MiB** is peak resident memory for the whole process, including startup and warmup. Executable bytes cover the entire unstripped suite, excluding dynamic libraries.
- **p95** is the nearest-rank 95th percentile of elapsed time spent updating, drawing and (on HDMI) submitting a frame, excluding pacing waits. **Late** counts completed draws that finished past their slot deadline. **Skip** counts fully expired slots that never started. Add the two to count missed deadlines. A late draw still counts toward FPS.
- The JSON includes the hardware, kernel, compiler, executable hash, frame counts and final framebuffer checksum. The checksum is outside timing. Compare matching end ticks and rate labels. It is a diagnostic, not proof of parity for every frame.
- Submission times do not tell us when a frame became visible. Panel cadence, input latency and event handling are outside the benchmark. See also the [showroom trials](../../docs/ZERO-W-REGRESSION.md). Temperature and throttle readings, when available, are snapshots at the beginning and end.

Run `make test-standard` for quick deterministic replay and report accounting checks. Use `make test-standard-display` with SDL3 for dummy-driver endpoint and upload checks. See the [recorded measurements](RESULTS.md) for the physical comparison.

## Repeated uncapped trials for RC4

For a local RC3 comparison use a fresh output directory for each configuration.

```sh
make test-standard test-standard-display
SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software python3 -B benchmarks/standard/repeat.py \
    build/logs/rc4-local build/benchmarks/standard/suite build/benchmarks/standard/check-display
```

Omit the second binary for headless-only measurements. The display check uses SDL software rendering and provides no hardware presentation evidence. Give each executable a distinct filename. The runner preserves one raw JSON file per process and a summary with executable hashes, sizes, process CPU, peak RSS, elapsed time and frame statistics. It rejects a changed final framebuffer hash for the same scene across trials or binaries.

The optional `--samples` argument applies only to active workloads at target 0. As in v1, warm a separate workload for 30 draws and initialize the measured workload at tick zero. Measure ticks 1–300 uncapped, then serialize wall times in draw order outside the timed interval. Three trials per scene use independent processes. The summary uses the arithmetic mean, the median of the middle pair and nearest-rank p95 and p99. Keep the original v1 idle, paced and 600-tick reports separate. Compare only matching ticks.

See the [M2 baseline](../../docs/RC4-BASELINE.md) for the first measurements and limitations.

## Repeatable Pi 3 HDMI comparison

After [ARM64 setup](../../README.md#cross-compile-for-64-bit-raspberry-pi-os-on-a-mac), connect HDMI to a Pi 3 Model B Rev 1.2 with an available KMS display. Set `ARM64_HOST` and, if needed, `ARM64_KEY` in your environment. Run from the repo root.

```sh
make benchmark-pi3-hdmi
```

Allow about two minutes. The board needs vcgencmd, SDL3 and a 720p60 mode. On the tested Lite image the private SDL snapshot supplies SDL dependencies. When VC4 is absent the runner also downloads temporary graphics libraries using the board's configured apt sources. This requires package indexes and network access. No package installation or service changes. It removes the private test directory on exit.

The v1 protocol uses the legacy Display path at 640×360 scaled 2×, KMSDRM OpenGL. Run three rounds with a fresh process per scene. Active scenes use VSync off, 30 warm-ups, reset to tick zero and 300 uncapped frames. The scrolling terminal, spectrum dashboard, sprite animation and seeded rainy rescue use the existing standard fixtures. The overlay clears the canvas and tints 640×302 with alternating .29 and .48 opacity. Idle sleeps ten seconds with VSync enabled after initial presentation. It tests quiescent submission overhead, not an application event loop.

Each new directory under `build/logs/pi3-hdmi/` retains the raw trials, summary and comparison. Compare medians of three trial statistics. Negative time deltas and positive throughput deltas indicate improvement. No speed thresholds. Treat small shifts as noise until repeated. Final hashes cover source pixels only. Uncapped FPS includes simulation, drawing and SDL submission and cannot establish panel refresh. The comparison rejects mismatched output or changed final pixels. Sample power state before each round and after every scene. Discard an entire round if active flags appear and retry up to twice per invocation. Historical flags alone are recorded. A rejected invocation leaves the references intact. Review environment warnings before attributing a change to code.

[rc3.json](pi3/rc3.json) is the permanent original. [latest.txt](pi3/latest.txt) selects the most recent reviewed release summary. When both refer to RC3 the report prints once. To promote a future release, review a clean tagged run, save its summary under a new name alongside RC3 and change only the latest pointer. Never update either reference from a normal benchmark run. Version the protocol separately if changing workloads or measurement rules.

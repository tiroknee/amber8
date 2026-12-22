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

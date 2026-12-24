# Phase 6.8.1 · Original Zero W showroom regression

## RC3 hardware recheck

At tag `v1.0.0-rc.3`, the 413,200-byte ARMv6 showroom passed QEMU and the physical Zero W Rev 1.1 software renderer tests. SHA-256 was `b284134a937def2c57541f375eda9b3137ebbf77c9f9f5ec7f971aa37a98f48a`. The temporary executable ran on Trixie with SDL 3.2.10, KMSDRM/OpenGL, 1280×720 at a reported 60 Hz and the ondemand governor. All 14 fullscreen readbacks passed and all saved BMP hashes matched the Mac software tour. The original showroom resumed with its previous process executable hash.

Receiver navigation submitted 39.92, 39.97 and 40.07 frames/s with VSync off. The earlier median was 39.72. Across runs the median drawing, upload, composition and present times were 5.63, 17.19, 0.063 and 1.89 ms. Median peak RSS was 60,780 KiB. With VSync and a 50% CPU budget, the final Spectrum sweep submitted 901 frames in 15.032 seconds (59.94/s) at 44.17% CPU. Three seconds idle used 0.61% CPU with no draws, uploads or presents. Temperature rose from 33.6°C to 36.9°C. Both throttle checks returned zero.

Local logs and hash lists are in `build/rc3-zero/`. This short synthetic tour did not measure physical keyboard latency, panel cadence or sustained thermal behavior. The flight timings below belong to the earlier development build.

## Phase 6.8.1 development build

This trial used the Raspberry Pi Zero W Rev 1.1, ARMv6, connected HDMI output and the existing user service. The development build uses SDL 3.2.10, KMSDRM and OpenGL at 1280×720 with 60 Hz reported by the display mode. The 640×360 framebuffer scales 2×. The governor was `ondemand`.

The 403,104-byte executable passed ARMv6 QEMU and the on-device software renderer before activation. The binary SHA-256 is `0608b2d516c12f41472440322663f4a21092c3206faa05c982da44d82d1ef731`. Deployment retained the prior executable as `showroom-rescue.previous`. The service uses fullscreen, input wait, partial uploads and a 50% showroom CPU budget. Sound Rescue defaults to 85%.

## Functional coverage

- Native tests, standalone consumer builds, AddressSanitizer and UndefinedBehaviorSanitizer on the Mac SDL test, native/WebAssembly parity, Chromium, ARM emulation and the Zero W SDL software tests passed. Browser checks include the directory, keyboard filtering and empty results.
- On the Pi the SDL software tests injected keyboard, touch, text and pointer input, including fullscreen changes, editor actions, sleep, wake and texture recovery. The fullscreen KMSDRM tour additionally checked receiver navigation, sleep and wake, all showroom scenes and directory interaction. It verified every output pixel against the scaled source in 14 readbacks. It also saved the logical images for visual review.
- The [directory](SHOWROOM.md#station-directory) exercises 24 synthetic stations. Searching for `lake` yields three matches. The tour selects Lake View, scrolls five records and cycles through Amber and Ice. Fullscreen gameplay trials used a separate seeded scene.

## Timing

These are SDL submissions per second. Physical panel cadence and end-to-end keyboard latency require separate observation. The [earlier measurements](ARCHITECTURE.md) used the same board. Receiver uses the median of three 300-frame runs after 30 warmups, with VSync off. The flight rows compare the second ten seconds after ten seconds of adaptation with partial updates enabled. The earlier flight values come from the paired budget comparison in section 9.

| Workload | Previous | Current | Current CPU |
|---|---:|---:|---:|
| Receiver navigation | 39.92 | 39.72 | — |
| Sound Rescue hover at 50% | 16.66 | 17.27 | 47.43% |
| Sound Rescue westbound at 50% | 15.86 | 16.05 | 47.48% |
| Sound Rescue hover at 85% | 29.54 | 29.54 | 79.18% |
| Sound Rescue westbound at 85% | 28.00 | 28.03 | 81.05% |

Receiver throughput decreased about 0.5%. Median drawing took 5.67 ms and texture upload 17.21 ms. Drawing p95 rose from 5.85 to 6.09 ms and upload p95 from 17.51 to 18.45 ms. Median peak RSS was 60,692 KiB versus 60,552 previously. The existing memory concern remains. These short samples do not establish long-term changes.

On the Mac, `make benchmark` measured receiver and text drawing at 27.375 and 51.042 µs before changes, 38.500 and 97.958 µs just after rebuild and 27.041 and 51.125 µs on repeat. Those numbers exclude presentation.

## Spectrum and idle

The adaptive partial-upload test used VSync and a 50% CPU budget. Each sweep lasted 15.031 seconds. The first started at 5 FPS and adapted to a 60 FPS target.

| Sweep | Presents | Submissions/s | CPU | Mean uploaded area |
|---|---:|---:|---:|---:|
| Learning | 675 | 44.91 | 33.26% | 9.79% |
| Second | 899 | 59.81 | 41.72% | 9.16% |
| Third | 901 | 59.94 | 42.36% | 9.15% |

The previous third sweep reached 59.86 submissions/s at 43.14% CPU. The three-second idle check after this run recorded 0.63% CPU and zero draws, uploads or presents. The temperature readings before the tour and after the benchmarks were 39.0°C and 40.1°C. Both throttling checks returned zero.

## Evidence and follow-up

All 14 saved Pi images matched the Mac tour pixel for pixel. Visual review covered the receiver before and after wake, widgets, reference, typography, symbols, art, Spectrum, editor, original and filtered directory, scrolled activity in Amber and Ice, and the seeded Sound Rescue scene. The reviewed captures showed no missing text, clipped controls or unexpected color changes. The live service was active after the tests and its process hash matched the tested executable.

Reproduce with the [deployment and regression procedure](../tools/pi/PI.md#physical-showroom-regression). Local logs and captures are in `build/phase681/` including `deploy.log`, `physical.log`, `pixels.log`, `mac/` and `pi-frames/`. The original Pi captures are in `~/amber8-review.0Mj8yX2K/screens/`. This development regression does not replace candidate testing. Physical key response, direct panel observation, sustained thermal behavior and Zero 2 W validation remain open.

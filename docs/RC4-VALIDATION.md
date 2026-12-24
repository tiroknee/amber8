# RC4 M7 · Compatibility and platform review

**Approved under [D74](DECISIONS.md#rc4-rendering-and-display).** SDL3 Display and input translation graduated together. The optional SDL3 package supports the documented C++17 API through 1.x, including the legacy paths and manual operations. Separately built games and hosts have no binary compatibility promise.

The [contract](RC4-API.md) covers Display options, outcomes, diagnostics, window and renderer management, automatic Canvas presentation, event handling and translation. Keep event waiting, AdaptiveRate, Effects and the Effects presentation overload experimental. Keep Core independent of SDL. M8 packaging and release approval remain separate.

## Fresh checks

| Environment | Result | Limits |
|---|---|---|
| macOS 27.2.1, Apple Silicon | Native tests passed, including 20 portable headers, 23 examples, reference frames, packed assets, no-allocation checks and idle behavior. All 14 logical showroom BMPs matched a fresh build of tagged RC3 byte for byte. | The tour used SDL dummy/software. |
| Cocoa and Metal | The [desktop test](TESTING.md#rc4-display-checks) exercised a real 2× window. It resized from 640×400 to 280×170 window units, entered fullscreen at 2992×1878 output pixels and restored 280×170. All four presentations used one upload in total. Synthetic center clicks mapped to the logical center. | One display. No move between densities, manual playtest or physical input latency measurement. |
| Independent consumers | Staged both distributions in separate temporary directories outside the checkout. Both status programs matched the reviewed frames. Core had no SDL linkage. The SDL3 example, original RC3 example, individual headers, both Effects include orders and mixed translation units passed. | Local staged trees. Release archives belong to M8. |
| SDL3 lifecycle and failures | Software readbacks, scaling, multiple windows, reference counting, input cancellation, exposure, reset, partial upload failure, retry and timing opt-out passed. Native Display and recovery tests passed AddressSanitizer and UndefinedBehaviorSanitizer. | Device failures were injected. |
| Physical Zero W and Pi 3 | Both ran the unchanged RC3 example, RC4 example, mixed-unit Display tests and recovery tests with SDL 3.2.10 dummy/software. The Pi 3 used staged libraries. The original Zero W game kept the same process ID. | No new HDMI trial. See M6 below. Neither board ran a Linux desktop session. |
| WebAssembly and offline Chromium | Native binary comparisons passed for sprites, input, widgets, typography and graphics. Node replay covered 1,077 showroom events, 65 rendered frames and 1,012 idle events. Offline keyboard, touch, inspection, palette, PNG and three sprite export depths passed. | Portable drawing and browser host only. |
| Windows x64 | LLVM-MinGW linked the RC3 and RC4 examples plus Display and recovery executables against SDL3 3.4.20. All four PE imports include SDL3.dll. | No Windows execution. |

**Remaining platform evidence.** A Linux desktop was unavailable. The Pi 3 was headless and the Mac Docker daemon was offline. Repeat the desktop test under a Linux window manager and check a move between displays with different densities when available. The primary physical Zero 2 W gate and RNET validation remain open before stable 1.0. The approval concerns the source interface only. No untested platform is marked verified.

## Performance review

- [M3](RC4-BLENDING.md) preserved scalar pixels and accelerated a 640×302 translucent fill by 3.02× on Zero W and 2.11× on Pi 3. These are drawing measurements.
- [M4](RC4-RENDERER.md) and [M5](RC4-DISPLAY.md) support the narrow Zero W renderer preference. On Pi 3 HDMI the bundled rescue scene used 10.8% less time and the overlay 10.5% less than RC3. The other three mean changes were under 0.5%. The dashboard uploaded 9.300% versus 9.277%. The static trial recorded zero uploads and presentations. M5 documents the timing of the final lifetime fix.
- [M6](RC4-RESCUE.md) exercised the separate Sound Rescue repository. All ten mean frame times improved on both HDMI boards. Pi 3 met the 33.33 ms budget on all 9,000 measured frames. Zero W improved from one to six scenes averaging 30 FPS. Rain, lightning, fog and wet wind still missed every frame. Zero W used a saved baseline with different instrumentation. Uncapped throughput does not measure panel cadence.
- Keep the performance build. The [file comparison](COMPACT-GAMES.md) shows standard ARM64 game executables growing from 220,976 to 243,088 bytes and ARMv6 from 250,084 to 268,640 bytes. The [size experiments](RC4-SIZE.md) stayed isolated. The [shared runtime investigation](ROADMAP.md#shared-runtime-investigation) was originally planned for RC5.

Local logs and the RC3 tour comparison are in `build/logs/m7/`. The separate `make benchmark` run measures headless drawing. Original baselines and reference files remain unchanged.

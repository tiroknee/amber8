# Amber8 roadmap

## 1.0.0-rc.5 · TrueType typography · D94–D100

Implemented the shared SDL3_ttf runtime, Pixel, Symbols and ANAKRON outlines, curated Atkinson faces and [Reading comparison](SHOWROOM.md#reading-font-comparison). See the [typography guide](api/typography.md).

The default widget and typography fixtures matched the pre-change RGB captures byte for byte. The new typeface fixture matched across native macOS, WebAssembly and a physical Pi 3. Standalone consumers, package staging, SDL software presentation, offline Chromium and ARM32 Zero W emulation passed.

### Warm drawing comparison

The table compares headers from 6a42a19 against the integrated runtime. Values are medians of per-run median draw times across six alternating pairs on the Mac and four on the Pi 3. Each run timed 300 frames after warm-up. The text and receiver benchmarks exercise the default Pixel style.

| Headless workload | Before | SDL3_ttf |
|---|---:|---:|
| Mac receiver | 27.2 µs | 26.8 µs |
| Mac text | 52.5 µs | 50.4 µs |
| Mac Sound Rescue | 93.9 µs | 95.5 µs |
| Pi 3 Sound Rescue | 2.140 ms | 2.152 ms |

Mac text benchmark peak process RSS rose from 2.56 to 10.87 MiB. The Sound Rescue benchmark checked every frame against the preserved reference. On the Pi 3 both builds ran at low priority alongside the existing game. The timing ranges overlapped. These measurements exclude startup, presentation and input latency.

Before release, check cold starts, sustained reading and live gameplay on real displays and repeat clean release checks. RNET integration remains separate.

**Phase 5 hardware validation remains open. Phase 6 is complete. RC5 supersedes RC4 for local integration. Phase 7 validates the candidate before stable 1.0.** See the [approved decisions](DECISIONS.md), [target specification](SPECIFICATION.md) and [deferred ideas](BACKLOG.md).

## Existing milestones

1. Complete — standalone canvas, clipped primitives, bitmap font and explicit invalidation. The sample radio frame matches the Phase 0 capture.
2. Complete — widgets, scrolling lists, command rows, keyboard navigation and three palettes. The RNET demo owns its actions. All four command strip selections match Phosphor.
3. Complete — shared GCC and Emscripten fixtures, Node parity, offline Canvas showroom, pixel inspection, keyboard and pointer controls, separate render and canvas counters.
3.5. Complete — UTF-8 bitmap symbols, Latin accents, terminal graphics and a searchable copy gallery.
3.6. Complete — packed 1-, 2- and 3-bit sprites, independent opacity masks, theme ramps and browser editor.
4. Complete — SDL3 streaming display, shared native showroom, event-driven input, application sleep, renderer tests and stage timings. Physical display validation remains in Phase 5.
5. [Original Zero W findings and architecture decisions](ARCHITECTURE.md) recorded. On a physical Pi Zero 2 W record OS, architecture, compiler, governor, temperature, throttling, renderer, resolution and refresh rate. Run repeated headless tests, then measure SDL3 presentation cadence, missed refreshes, input latency, idle CPU and RSS over a sustained run. Compare warm p95 against the actual refresh interval. Label emulation separately.

## Phase 6 · Build the 1.0.0-rc.1 candidate

See the [geometry](api/geometry.md), [Canvas](api/canvas.md), [colors and shapes](api/colors.md), [typography](api/typography.md), [sprites](api/sprites.md), [input](api/input.md), [layout](api/layout.md), [widgets](api/widgets.md) and [animation](api/animation.md) guides for implemented calls. The [consumer guide](USING-AMBER8.md) and [Phase 6.8 evidence](COMPATIBILITY.md) are available. See the [RC1 packages](RELEASE.md). RNET integration begins in Phase 7. Use synthetic consumer examples in Amber8. The allocation of later decisions to milestones is a proposed implementation order. Each milestone includes its own tests, guide updates and migration of affected examples, showroom code and benchmarks.

| Milestone | Scope | Acceptance evidence |
|---|---|---|
| 6.1 | Public boundaries, geometry, strong types, validation, results and versioning | Compile valid and invalid calls, check D39 limits before narrowing in debug and release, exercise geometry helpers, check typed failures, establish standalone compilation and allocation checks. |
| 6.2 | Canvas, views and invalidation | Verify move-only ownership, independent clones, copyable views, nested clipping, shared storage, translated dirty bounds, overlap merging, bounded fallback, retry after failed upload or presentation, and idle behavior. |
| 6.3 | Colors, palettes, opacity, shapes and opt-in effects | Check RGB and indexed output, derived widget colors and overrides, clipping and blending, full repaint on palette change and disabled-effect parity. Measure glow and scanlines separately. |
| 6.4 | Typography and text layout | Replace positional styling. Verify all nine anchors, odd-size rounding, exact-width fit, full Bold bounds, UTF-8, long words, three-period ellipses and measured versus rendered layout. |
| 6.5 | Sprite transformations and binary views | Test all depths, masks, clockwise turns on non-square sprites, flip–rotate–scale order and compiled assets. Publish raw and v1 binary fixtures before shipping a writer. Reject reserved bits, truncated or trailing bytes and arithmetic overflow. |
| 6.6 | Events, layout and presentation mapping | Replay strongly typed synthetic keyboard, text, pointer, touch and wheel input. Check splits, scaling, letterboxing and pointer mapping across hosts. |
| 6.7 | Widgets and stateful components | Migrate existing controls. Exercise single-line editing, selection, host clipboard, byte and character limits, scrolling, empty lists and large application-owned providers borrowed by reference. |
| 6.8 | Compatibility and documentation audit | Publish the application guide and run the fresh-agent test below. Verify the supported include set, migration guide and all public examples. Record performance differences and unresolved platform gaps. |
| 6.8.1 | Showroom and original Zero W regression | [Completed](ZERO-W-REGRESSION.md). Test the directory and existing demos, verify the deployed binary, compare fullscreen readbacks and repeat performance measurements. |
| 6.8.2 | Shared runtime architecture review | [Reviewed](SHARED-RUNTIME.md). Record whether a host can share Amber8 with separately compiled games using the existing public API. Document any compatibility issues before packaging RC1. |
| 6.9 | Package and release `1.0.0-rc.1` | [Packaged](RELEASE.md). Build a standalone consumer from unpacked core files and check optional adapters separately. Verify headers, documentation, examples, license, revision, version and changelog in each package before release. |

### 6.8 · Building applications with Amber8

- Link `docs/USING-AMBER8.md` prominently from the README and include both in every release package. Keep the root `AGENTS.md` focused on maintaining Amber8. Show consuming projects how to reference the guide from their own `AGENTS.md`.
- Cover installation, a complete working application, the rendering loop, API choices for common tasks, memory use, performance, pitfalls and unsupported functionality. Link to tested examples and the API reference.
- Give a fresh coding agent an empty project, a C++17 toolchain and only the headers and documentation staged for release. Without prior conversation, repository access or coaching, ask it to build and run a small application that renders a synthetic status screen and updates it after a state change.
- Verify that the application compiles, runs and produces both expected frames using public APIs. Record the prompt, build commands, results and documentation gaps. Fix gaps and repeat with a fresh agent until the test passes.

### 6.8.2 · Shared runtime architecture review

Before 6.9, trace how a host such as RNET could launch Sound Rescue, provide drawing and input services, and regain control on exit. Assess a versioned C interface, canvas and asset ownership, and compatibility between independently updated games and hosts. Preserve standalone header-only C++17 use and keep RNET unchanged.

Record the findings and flag any decisions that would be difficult to change after 1.0. This milestone is design review only. The [shared runtime investigation](#shared-runtime-investigation) will compare alternatives. Production implementation remains [deferred](BACKLOG.md).

### Verification throughout Phase 6

- Follow [testing guidance](TESTING.md). Run `make test` and `make benchmark` before and after drawing changes. Review pixel differences individually. Keep the reference and baselines frozen. Report skipped targets and performance changes without mandatory timing thresholds.
- Compile each supported header alone, link multiple translation units, compile guide examples and ensure incorrect type combinations fail compilation. Verify allocation-free drawing after initialization. Preserve prior generated assets and compare equivalent native and WASM pixels.
- Exercise an isolated consumer with no repository-only dependencies. For future 1.x releases, compile consumers from earlier stable versions. Preserve RC1 fixtures for migration and use the RC2 RGB fixtures for the proposed stable API.
- Maintain a Markdown index, getting-started guide, API overview, backend, performance and migration guides. Under `docs/api/` cover geometry, canvas, colors, typography, sprites, widgets, layout, input and animation. Document each public signature, parameters, defaults, result, limitations, behavior and working example. Keep [architecture](ARCHITECTURE.md), testing and roadmap current.

## Post-RC1 investigation · Compact game distribution

**Compression work is paused.** The following standalone research plan is separate from the shared runtime comparison and does not gate stable 1.0. See the [M6 findings](RC4-SIZE.md). Phase 7 and the scheduled 1.1 display investigation retain priority. D36 still applies. The [backlog priorities](BACKLOG.md#compact-games--unscheduled-proposals) do not approve new APIs or formats.

1. **Cross-build baseline recorded.** The [Sound Rescue measurements](COMPACT-GAMES.md) for a Pi 3 Model B running 64-bit Raspberry Pi OS give a provisional 62,108-byte standalone LTO package with ordinary XZ and 60,376 bytes with the ARM64 filter. The filtered package leaves 5,160 bytes before final verification and packaging costs. Neither build has been validated on the board.
2. **Next experiment — physical Pi validation.** Start with the matching Pi 3 target. Check installed libraries, decoder support and memory, package integrity, startup time and peak RSS. Explicitly exercise plain and Old School modes, including a demanding storm scene. Compare matching frames, flight controls and gameplay. Record drawing, upload, presentation and display cadence separately. Distinguish physical, emulated and desktop evidence. This trial leaves Phase 5 validation on the primary Zero 2 W open.
3. **Check the complete download.** Count all game-specific code, assets, metadata, package framing and actual RNET verification data against Sound Rescue’s 65,536-byte compressed target. Keep the result provisional while requirements are unknown. Report installed dependencies and required host updates separately. RNET owns transport and launch policy. Track radio framing, retries and transfer time separately.
4. **Make the measurements reusable.** Document the standalone build recipe and add a reproducible compressed-size report alongside synthetic rendering and memory benchmarks. Pin source revisions and local changes, OS, CPU, compiler, flags, libraries, compressor and package contents. Show raw, stripped, compressed and packaged bytes. Use maps for code and asset costs, vary one setting at a time and recompress whole packages. Verify repeat builds and frame parity. Keep the real consumer external and read-only. Use synthetic fixtures in Amber8 and report trends without a mandatory size threshold.
5. **Review the evidence.** Use the [shared runtime comparison](#shared-runtime-investigation) to assess the value of reuse across games and launch integration. Compare complete downloads and required host updates against the optimized standalone control before selecting an architecture.

## 1.0.0-rc.2 · RGB sprites, blitting and widget styling

D60–D65 reopen D36 for RGB sprites, clipped blitting, application-owned themes, optional adaptive rate goals, widget metrics and styling, and direct menu navigation. Compare direct and keyboard navigation across disabled items and wraparound. Compare default widget pixels with pre-D64 output and check custom menu and list input geometry. Check sampling interval boundaries, runtime changes, fixed rates and recovery with synthetic samples. Keep Green, Amber and Ice in the examples. Verify default colors, independent widget styles and pixel parity with the prior showroom. Preserve the RC1 tag and fixtures. Replace native indexed drawing with RGB, keep packed artwork in tools, migrate callers and verify v1 conversion, v2 validation, transforms, browser exports, native/WASM parity and package consumers. Compare the same moving sprites on both builds. Check blits against direct row copies, overlapping moves, source and destination clipping, masks, update bounds and Sound Rescue frames. Keep Canvas ownership unchanged. Revisit caller-provided storage with the 1.1 display work. Repeat platform checks before stable 1.0. Publication needs separate approval.

## 1.0.0-rc.3 · E Ink preview, typography specimens and ARM64 builds

Keep the [ARM64 workflow](../README.md#cross-compile-for-64-bit-raspberry-pi-os-on-a-mac) separate from Zero W builds. The compact game investigation remains independent.

### D66: E Ink preview and 16-tone themed UI

Add the neutral showroom theme and the additive 16-tone helper; keep the RGB core and legacy eight-tone art compatible. Validate native/browser palette selection, grayscale levels, idle behavior and spectrum partial-update parity. A real panel, fast typing, refresh modes, ghosting and energy measurements are future hardware verification; no hardware selection or release is implied.

### D67: Selected terminal and reading faces

The original D67 specimen was the visual reference. The runtime plan is superseded by D94–D100. Preserve the individual font licenses.

## RC4 milestones

**1.0.0-rc.4 · Rendering performance and SDL3 display ownership.** [D68–D93](DECISIONS.md#rc4-rendering-and-display) define scope. M1, the four API reviews and M2 measurements are complete. M2 and [M3 blending measurements](RC4-BLENDING.md) reviewed. [M4 renderer measurements](RC4-RENDERER.md) approved. [M5 display measurements](RC4-DISPLAY.md) approved. [M6 Sound Rescue results](RC4-RESCUE.md) reviewed. [M7 graduation](RC4-VALIDATION.md) approved. M8 requires review before publication. Keep RNET independent until Phase 7.

| Stage | Deliverable and review |
|---|---|
| M1 | Complete. The [consolidated API specification](RC4-API.md) incorporates final decisions D90–D93. |
| M2 | Complete. Preserved RC3 and the external prototype. Recorded Mac, ARM64 and physical Zero W [baseline measurements](RC4-BASELINE.md) and parity checks. |
| M3 | Approved. Compared both table layouts and scalar fills across four targets. Repeated-color reuse and composition remain benchmark experiments. See [results and parity](RC4-BLENDING.md). |
| M4 | [Renderer comparison](RC4-RENDERER.md) approved. Checked format, access, blending, partial uploads, unavailable drivers, fallback, texture recreation and output pixels. Review before adopting defaults. |
| M5 | [Approved](RC4-DISPLAY.md). SDL3 interface, optional package, example, lifecycle, input, resizing, recovery, effects, diagnostics and timing. |
| M6 | [Reviewed](RC4-RESCUE.md). Sound Rescue uses the matching local SDL3 package in its own repository. Preserve the performance build. |
| M7 | [Approved](RC4-VALIDATION.md). SDL3 Display and input translation graduated together under D74. Effects and its Display overload, AdaptiveRate and event waiting remain experimental. |
| M8 | Verify candidate archives, licenses, revisions, checksums and isolated package smoke tests. Review unresolved results and release readiness. Obtain separate approval before publication. |

New public APIs outside the reviewed contract require separate approval. Update callers, tests, examples and documentation with each implementation milestone. Run `make test` and `make benchmark` before and after drawing changes. Keep generated data under `build/` and never refresh `baseline/` automatically.

### Reproducibility and benchmark protocol

1. Pin Amber8 tag `v1.0.0-rc.3` and record exact external source revisions, local changes and vendored Amber8 revision. In Sound Rescue preserve a checksummed snapshot of `build/profile/` including base, intermediate and grouped variants, raw logs, parity streams or hashes, generators, harness and referenced build scripts before cleaning or regenerating anything. Retain the modified variant entry points separately because the compile helper copies the baseline harness over them. Verify the snapshot and record build commands, flags and toolchain versions. Keep game code and assets outside Amber8. Use synthetic library fixtures.
2. Reproduce the historical one-warm-up, 24-frame uncapped run separately from the new standard. Compare final hashes only at matching ticks. Repeat the 1,200-frame Mac comparison and collect matching hardware hashes. The original grouped run combined renderer changes, channel tables, storm composition and fog reuse. Its results cannot establish individual gains.
3. For RC4 and future standard workloads run at least three trials per configuration, each with 30 warm-up and 300 measured frames. Measure cold startup separately. Hold resolution, seeds, input, artwork and tick sequences fixed. Compare RC3, one change at a time and combined variants. Separate uncapped, paced, VSync and adaptive trials. Record hardware, OS, compiler, SDL, driver, actual renderer and texture, output mode, governor, temperature and throttling.
4. Save raw samples and comparison reports. Report mean, median, p95 and p99 frame times, CPU, peak RSS, stack use and binary size. Split simulation, CPU drawing, effects, upload, composition and presentation. Compare full, sparse, fragmented, scrolling and idle updates. Track missed deadlines and distinguish submission throughput from observed panel cadence and input latency. Investigate regressions without imposing percentage thresholds.
5. Check exact scalar parity at rounding boundaries, opacity extremes, every channel value, clipped and nested views, dirty batches and threshold edges. Benchmark texture format and access across renderers with the same art. Hold nearest sampling fixed for accepted output. Use blending controls only with valid output comparisons. Test a successful partial upload followed by failure, clean exposure, reset with no dirty pixels, minimization and restoration.

### Consumer and platform evidence

- Exercise title, clear flight, rain, breeze, lightning, fog, wind, wet wind, gale and high scores. Keep 640×360 content and 1280×720 HDMI on the original Zero W. Aim for 30 FPS (33.33 ms) without sacrificing resolution, artwork, effects, responsiveness or gameplay. Document remaining misses. The target is not a blanket release threshold.
- Compare plain and Old School modes, initial background, glow neighbors, controls including Shift boost and F3, focus pause, animation and independent 60 Hz simulation under stalls. Verify proportional and integer resizing, below-logical sizes, letterbox edges, mouse and touch cancellation, fullscreen restore, high-DPI transitions, multiple windows and shutdown order. Compare logical pixels separately from scaled readbacks and physical observations.
- Cover interactive macOS and Linux desktop, Windows compatibility and applicable runtime checks, physical original ARMv6 Zero W and physical ARM64 Pi, native/WASM parity and offline browser behavior. Report skipped targets. Distinguish cross-builds, emulation, dummy drivers and hardware. Preserve the separate primary Zero 2 W release gate.
- Build each supported header independently and test both packages outside the checkout. Exercise RC3 source usage, optional Effects include order and mixed translation units. Confirm Core needs no SDL and disabled effects and timings carry no extra rendering or clock work.

## Shared runtime investigation

**Separate research following RC5.** Compare standalone Sound Rescue, a dynamically linked Amber8 library and a game module using services supplied by a host. Start with the [existing architecture review](SHARED-RUNTIME.md). Use isolated prototypes and matching performance optimization, input sequences and artwork. Compare executable bytes, game-only download contents, installed runtime cost, memory, launch and return, frame times, controls and pixel parity. Keep compression tuning and the compressed size target on hold.

Review findings before selecting any architecture or changing a public interface. Preserve standalone C++17 use with the RC5 typography runtime. Keep RNET independent until Phase 7.

## Phase 7 · Validate the candidate before stable 1.0

1. Pin the candidate in RNET. Use an explicit storage version to migrate legacy saved and built-in icons to LSB-first once. Expand these compact sources to RGB when loaded or rethemed. Repeat the migration check on already updated data. Verify no double conversion, four brightness levels, selection and both themes using synthetic fixtures.
2. Exercise representative RNET screens, keyboard and pointer navigation, scrolling, message layout, palette changes and idle redraws. Record regressions and return API gaps for review under D36.
3. Complete official platform validation and review the evidence before tagging stable `1.0.0`. Apply the RC4 graduation decision to Display and input translation. Platform support alone does not promote experimental interfaces.

| Support target | Evidence for stable release |
|---|---|
| Pi Zero 2 W, primary | Complete the physical Phase 5 run above on the candidate and exercise RNET screen workloads. |
| Original Pi Zero W | [RC3 hardware recheck passed](ZERO-W-REGRESSION.md#rc3-hardware-recheck). Physical keyboard response and panel cadence remain unverified. |
| macOS development and Linux desktop | Build and exercise the standalone consumer and native host on each. Distinguish interactive presentation from dummy-driver checks. |
| WebAssembly | Run native parity and offline browser checks, including input and scaling. |
| Pi 3, 4 and 5 | Compatibility expected, validation pending. Outside the official release gate. |
| Windows and other C++17 targets | Windows is best effort. Other targets receive portable core only. |

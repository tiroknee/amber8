# Amber8 roadmap

**Phase 5 hardware validation remains open. Phase 6 is complete. Phase 7 validates RC3 before stable 1.0.** See the [approved decisions](DECISIONS.md), [target specification](SPECIFICATION.md) and [deferred ideas](BACKLOG.md).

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

Record the findings and flag any decisions that would be difficult to change after 1.0. This milestone is design review only. [Runtime implementation](BACKLOG.md) is deferred until after RC1 with no release assigned.

### Verification throughout Phase 6

- Follow [testing guidance](TESTING.md). Run `make test` and `make benchmark` before and after drawing changes. Review pixel differences individually. Keep the reference and baselines frozen. Report skipped targets and performance changes without mandatory timing thresholds.
- Compile each supported header alone, link multiple translation units, compile guide examples and ensure incorrect type combinations fail compilation. Verify allocation-free drawing after initialization. Preserve prior generated assets and compare equivalent native and WASM pixels.
- Exercise an isolated consumer with no repository-only dependencies. For future 1.x releases, compile consumers from earlier stable versions. Preserve RC1 fixtures for migration and use the RC2 RGB fixtures for the proposed stable API.
- Maintain a Markdown index, getting-started guide, API overview, backend, performance and migration guides. Under `docs/api/` cover geometry, canvas, colors, typography, sprites, widgets, layout, input and animation. Document each public signature, parameters, defaults, result, limitations, behavior and working example. Keep [architecture](ARCHITECTURE.md), testing and roadmap current.

## Post-RC1 investigation · Compact game distribution

**Validate standalone distribution first.** This investigation has no assigned release and does not gate stable 1.0. Phase 7 and the scheduled 1.1 display investigation retain priority. D36 still applies. The [backlog priorities](BACKLOG.md#compact-games--unscheduled-proposals) do not approve new APIs or formats.

1. **Cross-build baseline recorded.** The [Sound Rescue measurements](COMPACT-GAMES.md) for a Pi 3 Model B running 64-bit Raspberry Pi OS give a provisional 62,108-byte standalone LTO package with ordinary XZ and 60,376 bytes with the ARM64 filter. The filtered package leaves 5,160 bytes before final verification and packaging costs. Neither build has been validated on the board.
2. **Next experiment — physical Pi validation.** Start with the matching Pi 3 target. Check installed libraries, decoder support and memory, package integrity, startup time and peak RSS. Explicitly exercise plain and Old School modes, including a demanding storm scene. Compare matching frames, flight controls and gameplay. Record drawing, upload, presentation and display cadence separately. Distinguish physical, emulated and desktop evidence. This trial leaves Phase 5 validation on the primary Zero 2 W open.
3. **Check the complete download.** Count all game-specific code, assets, metadata, package framing and actual RNET verification data against Sound Rescue’s 65,536-byte compressed target. Keep the result provisional while requirements are unknown. Report installed dependencies and required host updates separately. RNET owns transport and launch policy. Track radio framing, retries and transfer time separately.
4. **Make the measurements reusable.** Document the standalone build recipe and add a reproducible compressed-size report alongside synthetic rendering and memory benchmarks. Pin source revisions and local changes, OS, CPU, compiler, flags, libraries, compressor and package contents. Show raw, stripped, compressed and packaged bytes. Use maps for code and asset costs, vary one setting at a time and recompress whole packages. Verify repeat builds and frame parity. Keep the real consumer external and read-only. Use synthetic fixtures in Amber8 and report trends without a mandatory size threshold.
5. **Review the evidence.** Revisit the [shared runtime design](SHARED-RUNTIME.md) only if final overhead consumes the margin, multiple games could share substantial code or launch integration has independent value. Compare complete downloads and required host updates against the optimized standalone control before selecting an architecture.

## 1.0.0-rc.2 · RGB sprites, blitting and widget styling

D60–D65 reopen D36 for RGB sprites, clipped blitting, application-owned themes, optional adaptive rate goals, widget metrics and styling, and direct menu navigation. Compare direct and keyboard navigation across disabled items and wraparound. Compare default widget pixels with pre-D64 output and check custom menu and list input geometry. Check sampling interval boundaries, runtime changes, fixed rates and recovery with synthetic samples. Keep Green, Amber and Ice in the examples. Verify default colors, independent widget styles and pixel parity with the prior showroom. Preserve the RC1 tag and fixtures. Replace native indexed drawing with RGB, keep packed artwork in tools, migrate callers and verify v1 conversion, v2 validation, transforms, browser exports, native/WASM parity and package consumers. Compare the same moving sprites on both builds. Check blits against direct row copies, overlapping moves, source and destination clipping, masks, update bounds and Sound Rescue frames. Keep Canvas ownership unchanged. Revisit caller-provided storage with the 1.1 display work. Repeat platform checks before stable 1.0. Publication needs separate approval.

## 1.0.0-rc.3 · E Ink preview, typography specimens and ARM64 builds

Keep the [ARM64 workflow](../README.md#cross-compile-for-64-bit-raspberry-pi-os-on-a-mac) separate from Zero W builds. The compact game investigation remains independent.

### D66: E Ink preview and 16-tone themed UI

Add the neutral showroom theme and the additive 16-tone helper; keep the RGB core and legacy eight-tone art compatible. Validate native/browser palette selection, grayscale levels, idle behavior and spectrum partial-update parity. A real panel, fast typing, refresh modes, ghosting and energy measurements are future hardware verification; no hardware selection or release is implied.

### D67: Selected terminal and reading faces

Use ANAKRON 8×12 as the normal terminal face, Atkinson Hyperlegible Next Regular as the proportional long-form reading face, and retain the original Amber8 5×7 for dense and legacy users. The shared showroom comparison is implemented with pinned, offline-generated atlases; the production font integration remains a separate compatibility task. Validate actual target display size, one-bit legibility, glyph inventory and fallback, native size choices, layout and memory/rendering costs before exposing additional stable typography APIs or migrating existing widgets. Keep both font licenses with any redistributed atlas.

## Phase 7 · Validate the candidate before stable 1.0

1. Pin the candidate in RNET. Use an explicit storage version to migrate legacy saved and built-in icons to LSB-first once. Expand these compact sources to RGB when loaded or rethemed. Repeat the migration check on already updated data. Verify no double conversion, four brightness levels, selection and both themes using synthetic fixtures.
2. Exercise representative RNET screens, keyboard and pointer navigation, scrolling, message layout, palette changes and idle redraws. Record regressions and return API gaps for review under D36.
3. Complete official platform validation and review the evidence before tagging stable `1.0.0`. The experimental SDL3 interface retains its classification even on officially supported systems.

| Support target | Evidence for stable release |
|---|---|
| Pi Zero 2 W, primary | Complete the physical Phase 5 run above on the candidate and exercise RNET screen workloads. |
| Original Pi Zero W | Recheck the candidate on hardware. Historical ARMv6 trials and QEMU results remain separate evidence. |
| macOS development and Linux desktop | Build and exercise the standalone consumer and native host on each. Distinguish interactive presentation from dummy-driver checks. |
| WebAssembly | Run native parity and offline browser checks, including input and scaling. |
| Pi 3, 4 and 5 | Compatibility expected, validation pending. Outside the official release gate. |
| Windows and other C++17 targets | Windows is best effort. Other targets receive portable core only. |

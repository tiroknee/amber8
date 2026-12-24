# Amber8 backlog

The [1.0 scope](DECISIONS.md) is frozen under D36 after the D60–D93 decisions. A new feature needs explicit approval to enter 1.0, including one identified during RNET validation. Record the use case, impact on compatibility, memory and tests, and the decision before scheduling it.

## 1.1 · High priority · Reduce Raspberry Pi display overhead

[RC4](RC4-API.md) brings SDL3 renderer, texture and dirty-upload comparisons forward. Carry their results into the remaining 1.1 investigation.

**After 1.0 ships**, evaluate GPU-resident layers, tinting, opacity and compositing against the RC4 CPU path. Measure end-to-end transfers, frame time, memory, binary size and dependency cost. Check precision, ordering, pixel parity, portability and fallback. Keep weather in the game. Exclusive fullscreen and mode switching remain unscheduled.

Investigate how much CPU time and memory we can free for application logic while preserving the 1.x API, pixel output and input behavior. Keep SDL3 for 1.0 and as the comparison path. The investigation is scheduled for 1.1. Backend selection remains open.

### CPU blending follow-up

[M3 experiments](RC4-BLENDING.md) found benefits for repeated colors on uniform blocks and for two ordered blends on identical bounds. Revisit only with representative inputs, preserved intermediate rounding and no penalty for mixed pixels. Any new public operation requires separate approval.

### Framebuffer ownership review

Under D61, revisit caller-provided framebuffer storage alongside the 1.1 display measurements. Check whether a real backend saves a copy or needs preallocated, padded rows. Review lifetime, presentation retries and compatibility with owned canvases before approving any new interface. RC2 only borrows source pixels for copying.

### Why this matters

The [pre-release measurements](../benchmarks/standard/RESULTS.md) used a physical original Zero W Rev 1.1, a 640 × 360 canvas and 1280 × 720 HDMI at 60 Hz through SDL3 KMSDRM and OpenGL.

- At 30 FPS, terminal CPU rose from 14% of one core headless to 72% with HDMI. Peak process RSS rose from 3.69 to 59.15 MiB. Full-frame texture uploads averaged 17.72 ms of the 20.45 ms spent in display calls per frame.
- The dashboard uploaded 11.8% of the canvas on average at 30 FPS and spent 5.52 ms uploading. At a 60 FPS target it submitted 60 frames/s, versus 37.31 for the terminal and 35.55 for sprites.
- Rainy Sound Rescue reached 23.18 draws/s headless and 14.22 submissions/s on HDMI at a 30 FPS target. Drawing alone already exceeded the frame budget. Track this separately from display cost.

### How to resume

1. **Establish the shipped baseline.** Follow the [Pi setup](../tools/pi/PI.md) and [standard suite](../benchmarks/standard/README.md). From the 1.0 release, run `make test-standard-display` for software checks and `make benchmark-pair-zero` with HDMI connected. The latter pauses and restores the showroom. Save `zero.quiet.json`, `hdmi.json` and `comparison.md` from `build/benchmarks/standard/` under a versioned directory in `build/logs/` before rerunning. Record the revision, SDL and Mesa versions, display mode, governor, temperature and throttling.
2. **Extend the RC4 SDL3 comparisons.** Start with the [adapter](../backends/sdl3/display.hpp) and [stage timings](../benchmarks/standard/output.hpp). Compare full uploads with changed regions for scrolling text and moving sprites. Reuse RC4 format and GLES2 measurements where comparable. Test texture rotation separately. Check whether work moves between upload and present. [Earlier trials](ARCHITECTURE.md) found SDL software slower and more memory hungry.
3. **Evaluate direct DRM/KMS.** SDL already uses KMSDRM. The question is whether scanning out double-buffered XRGB8888 frames with page flips and hardware 2× scaling can bypass texture uploads and reduce memory use. The Zero W plane advertised XR24. Verify scaling, pitch, buffer ownership, synchronization and recovery on hardware. Start with a copy from the existing canvas. Keep platform code in an experimental host adapter and review caller-provided storage separately if needed.
4. **Decide from repeated paired trials.** Keep the same inputs, seeds, resolution and 15/30/60 FPS and uncapped cases. Compare CPU, peak RSS, frame-time p95, late and skipped slots, and stage costs. Check matching-tick canvas hashes and inspect scaled output for filtering, color errors and tearing. Measure input latency, idle CPU with input enabled and actual panel cadence separately. Repeat on the primary Zero 2 W before recommending a default. Document gains, regressions and maintenance costs even if SDL3 remains the best choice.

**Exploratory goals** on the original Zero W are under 30% CPU for the terminal at 30 FPS, under 16 MiB terminal peak RSS, 60 FPS full-screen animation and under 1% idle CPU with input enabled. These are proposed comparison points only. No release gates or automated performance thresholds are approved.

## Compact games · Unscheduled proposals

The [RC5 runtime comparison](ROADMAP.md#rc5-shared-runtime-investigation) is scheduled. Runtime adoption and the proposals below remain open. Preserve standalone C++17 and existing packed assets. Measure executable size, memory, Pi frame cost, pixel and gameplay differences in both modes and any cost to consumers that omit a feature. [Compression work](ROADMAP.md#post-rc1-investigation--compact-game-distribution) is paused.

### High priority

| Work | Acceptance evidence |
|---|---|
| Asset tooling for compact source artwork | Pack readable rows and palette symbols into deterministic LSB-first color and mask planes at compile time. Validate row widths, palette limits, unknown symbols and transparency. Match existing bytes and clipped, mirrored pixels. Verify no runtime conversion code ships. Consider an offline tool only if needed. |
| Legacy text centering recipe | Extend the [anchor documentation](api/typography.md) with a measured-width recipe for legacy centering. Test odd and even widths at multiple scales and negative positions. Preserve default rounding and the existing API. |

### Medium priority

Keep helicopter pitch and fractional scaling in the game. The current grouped rectangles handle this case. Evaluate reusable spans before reconsidering specialized transforms.

| Experiment | Acceptance evidence |
|---|---|
| Batched spans and palette-indexed rectangles | Compare grouped fills with spans using mirrored synthetic art, pivot offsets, fractional rounding and pitch extremes. Check draw order, clipping and total decoder cost. |
| Held keys and bindings over KeyEvent | Check simultaneous flight, boost and winch, overlapping bindings, either Shift release, repeats and focus loss. Games define actions. |
| Sprite sequences over transforms and animation samples | Compare shared pivots, frame references and durations with procedural birds, rotors and fire. Test flips, loops, skipped frames, pause and exact one-shot completion. |
| Local radial fill | Compare clipped lights with game loops independently of display glow. Check opacity, falloff, overlapping edges and output with display effects off. |

### Deferred

| Proposal | Revisit when |
|---|---|
| Optional runtime using the [6.8.2 service table](SHARED-RUNTIME.md) | Compare standalone, shared library and hosted builds in [Amber8 RC5](ROADMAP.md#rc5-shared-runtime-investigation). Implementation needs separate review. Review OS, CPU, trust and isolation first. Measure empty module overhead, host growth and incremental savings from drawing, fonts, effects, clock, presentation, input and scoped storage. Compare batched weather drawing and bounded pixel access with individual callbacks. Check buffer lifetime, version and capability rejection, failed startup, repeated exit, focus restoration and quit. |
| Compact palettes in asset tools | D60 provides full RGB rendering. Compare wider indexed storage only if compact source art needs more colors. Include palette and decoder costs. |
| Fixed-step accumulator | Another game needs shared simulation timing. Compare explicit time, bounded catch-up and remainders with subdivided flight and 60 Hz replay. Check stalls, pause, rescue outcomes and handling across refresh rates. |
| Synthetic game and adoption guide | After host design approval, compare standalone, hosted and compact-art builds with identical inputs. Document core and SDL selection, drawing, input and timing migration. Show existing lines, circles, anchored text, outlines, CanvasView and TextInput where they match the controls and pixels. Verify consumer savings externally. |

## Unscheduled ideas

| Deferred idea | Revisit when |
|---|---|
| Production terminal and reading typography | D67 selects ANAKRON 8×12 and Atkinson Hyperlegible Next Regular; the showroom implements ASCII specimens. Validate glyph coverage, fallback, size choices, memory, rendering and E Ink legibility before adding a supported multi-font interface. The stable 5×7 API is unchanged. |
| Additive, multiply and invert blending | A measured effect or selected-state rendering need justifies more modes. |
| Arbitrary polygons, fractional sprite scaling or arbitrary rotations | A concrete use case warrants separate pixel fidelity and throughput tests. |
| TextArea, dialogs, tabs, sliders and other additional controls | Repeated application code demonstrates a reusable interaction. |
| Text undo, redo, autocomplete and suggestions | Buffer ownership and bounded history requirements are understood. |
| Shared editor support for two-bit icons | RNET needs editing beyond its existing tools. |
| Additional CRT effects and image decoders | An application justifies the memory cost beyond optional glow, scanlines and offline conversion. |
| Automated performance limits | Repeated target-specific runs establish reliable thresholds. |
| Generated HTML reference | A searchable site adds value beyond the offline Markdown guides. |

## Evidence still needed

Experimental adaptive timing, pixel editing, display effects and SDL3 remain available for evaluation. Promotion needs a separate compatibility review. Pi 3, 4 and 5 validation and stronger Windows support have no scheduled milestone. Official target validation remains on the [roadmap](ROADMAP.md).

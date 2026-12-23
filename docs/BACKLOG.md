# Amber8 backlog

The [1.0 scope](DECISIONS.md) is frozen under D36 after the D60–D67 decisions. A new feature needs explicit approval to enter 1.0, including one identified during RNET validation. Record the use case, impact on compatibility, memory and tests, and the decision before scheduling it.

## 1.1 · High priority · Reduce Raspberry Pi display overhead

**Start after 1.0 ships.** Investigate how much CPU time and memory we can free for application logic while preserving the 1.x API, pixel output and input behavior. Keep SDL3 for 1.0 and as the comparison path. The investigation is scheduled for 1.1. Backend selection remains open.

### Framebuffer ownership review

Under D61, revisit caller-provided framebuffer storage alongside the 1.1 display measurements. Check whether a real backend saves a copy or needs preallocated, padded rows. Review lifetime, presentation retries and compatibility with owned canvases before approving any new interface. RC2 only borrows source pixels for copying.

### Why this matters

The [pre-release measurements](../benchmarks/standard/RESULTS.md) used a physical original Zero W Rev 1.1, a 640 × 360 canvas and 1280 × 720 HDMI at 60 Hz through SDL3 KMSDRM and OpenGL.

- At 30 FPS, terminal CPU rose from 14% of one core headless to 72% with HDMI. Peak process RSS rose from 3.69 to 59.15 MiB. Full-frame texture uploads averaged 17.72 ms of the 20.45 ms spent in display calls per frame.
- The dashboard uploaded 11.8% of the canvas on average at 30 FPS and spent 5.52 ms uploading. At a 60 FPS target it submitted 60 frames/s, versus 37.31 for the terminal and 35.55 for sprites.
- Rainy Sound Rescue reached 23.18 draws/s headless and 14.22 submissions/s on HDMI at a 30 FPS target. Drawing alone already exceeded the frame budget. Track this separately from display cost.

### How to resume

1. **Establish the shipped baseline.** Follow the [Pi setup](../tools/pi/PI.md) and [standard suite](../benchmarks/standard/README.md). From the 1.0 release, run `make test-standard-display` for software checks and `make benchmark-pair-zero` with HDMI connected. The latter pauses and restores the showroom. Save `zero.quiet.json`, `hdmi.json` and `comparison.md` from `build/benchmarks/standard/` under a versioned directory in `build/logs/` before rerunning. Record the revision, SDL and Mesa versions, display mode, governor, temperature and throttling.
2. **Isolate changes in SDL3.** Start with the [adapter](../backends/sdl3/display.hpp) and [stage timings](../benchmarks/standard/output.hpp). Compare full uploads with changed regions for scrolling text and moving sprites. Test texture rotation, compatible pixel formats and GLES2 individually. Check whether work moves between upload and present. [Earlier trials](ARCHITECTURE.md) found SDL software slower and more memory hungry.
3. **Evaluate direct DRM/KMS.** SDL already uses KMSDRM. The question is whether scanning out double-buffered XRGB8888 frames with page flips and hardware 2× scaling can bypass texture uploads and reduce memory use. The Zero W plane advertised XR24. Verify scaling, pitch, buffer ownership, synchronization and recovery on hardware. Start with a copy from the existing canvas. Keep platform code in an experimental host adapter and review caller-provided storage separately if needed.
4. **Decide from repeated paired trials.** Keep the same inputs, seeds, resolution and 15/30/60 FPS and uncapped cases. Compare CPU, peak RSS, frame-time p95, late and skipped slots, and stage costs. Check matching-tick canvas hashes and inspect scaled output for filtering, color errors and tearing. Measure input latency, idle CPU with input enabled and actual panel cadence separately. Repeat on the primary Zero 2 W before recommending a default. Document gains, regressions and maintenance costs even if SDL3 remains the best choice.

**Exploratory goals** on the original Zero W are under 30% CPU for the terminal at 30 FPS, under 16 MiB terminal peak RSS, 60 FPS full-screen animation and under 1% idle CPU with input enabled. These are proposed comparison points only. No release gates or automated performance thresholds are approved.

## Unscheduled ideas

| Deferred idea | Revisit when |
|---|---|
| Optional shared runtime for games | After RC1, use the [Phase 6.8.2 review](ROADMAP.md) to guide implementation. Evaluate game-only package size, memory use, rendering performance and return to the host on exit. |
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

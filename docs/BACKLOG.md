# Amber8 backlog

The [1.0 scope](DECISIONS.md) is frozen under D36. These are uncommitted possibilities with no release assignment. A new feature needs explicit approval to enter 1.0, including one identified during RNET validation. Record the use case, impact on compatibility, memory and tests, and the decision before scheduling it.

| Deferred idea | Revisit when |
|---|---|
| Optional shared runtime for games | After RC1, use the [Phase 6.8.2 review](ROADMAP.md) to guide implementation. Evaluate game-only package size, memory use, rendering performance and return to the host on exit. |
| Optional smoother typeface | After RC1, compare body text against Amber8 Regular at the same panel size, including line density, glyph coverage, memory and rendering time. No typeface or release has been selected. |
| Caller-provided framebuffer storage | A target needs preallocated display memory or tighter control over initialization. |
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

# Amber8 roadmap

1. Complete — standalone canvas, clipped primitives, bitmap font and explicit invalidation. The sample radio frame matches the Phase 0 capture.
2. Complete — widgets, scrolling lists, command rows, keyboard navigation and three palettes. The RNET demo owns its actions. All four command strip selections match Phosphor.
3. Complete — shared GCC and Emscripten fixtures, Node parity, offline Canvas showroom, pixel inspection, keyboard and pointer controls, separate render and canvas counters.
3.5. Complete — UTF-8 bitmap symbols, Latin accents, terminal graphics and a searchable copy gallery.
3.6. Complete — packed 1-, 2- and 3-bit sprites, independent opacity masks, theme ramps and browser editor.
4. Complete — SDL3 streaming display, shared native showroom, event-driven input, application sleep, renderer tests and stage timings. Physical display validation remains in Phase 5.
5. [Original Zero W findings and architecture decisions](ARCHITECTURE.md) recorded. On a physical Pi Zero 2 W record OS, architecture, compiler, governor, temperature, throttling, renderer, resolution and refresh rate. Run repeated headless tests, then measure SDL3 presentation cadence, missed refreshes, input latency, idle CPU and RSS over a sustained run. Compare warm p95 against the actual refresh interval. Label emulation separately.
6. Stabilize the public API and package the core and optional backends separately.

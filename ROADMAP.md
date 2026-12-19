# Amber8 roadmap

1. Complete — standalone canvas, clipped primitives, bitmap font and explicit invalidation. The sample radio frame matches the Phase 0 capture.
2. Complete — widgets, scrolling lists, command rows, keyboard navigation and three palettes. The RNET demo owns its actions. All four command strip selections match Phosphor.
3. Compile the same fixtures with GCC and Emscripten. Run WASM under Node, compare RGB bytes and update sequences to native for all workloads, and report the first mismatched coordinate. Fix clock, channel order and random draw order before accepting parity.
4. Add an SDL3 host with a streaming texture, integer scaling, keyboard navigation and expose handling. Test sleep, wake and cursor-only presentation. Record upload and present latency separately.
5. Build a local browser showroom using the same WASM module and Canvas. Provide keyboard controls, fixture selection, pixel inspection and separate render and animation-frame counters. Test offline. Keep publishing disabled.
6. On a physical Pi Zero 2 W record OS, architecture, compiler, governor, temperature, throttling, renderer, resolution and refresh rate. Run repeated headless tests, then measure SDL3 presentation cadence, missed refreshes, input latency, idle CPU and RSS over a sustained run. Compare warm p95 against the actual refresh interval. Label emulation separately.

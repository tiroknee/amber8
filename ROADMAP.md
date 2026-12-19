# Amber8 roadmap

1. Extract a pixel surface, clipped primitives, bitmap text, menu selection and invalidation into a host-independent C++17 core. Keep RNET commands in the application. Compare extracted operations against the frozen oracle and review pixel differences before replacing any caller.
2. Compile the same fixtures with GCC and Emscripten. Run WASM under Node, compare RGB bytes and update sequences to native for all workloads, and report the first mismatched coordinate. Fix clock, channel order and random draw order before accepting parity.
3. Add an SDL3 host with a streaming texture, integer scaling, keyboard navigation and expose handling. Test sleep, wake and cursor-only presentation. Record upload and present latency separately.
4. Build a local browser showroom using the same WASM module and Canvas. Provide keyboard controls, fixture selection, pixel inspection and separate render and animation-frame counters. Test offline. Keep publishing disabled.
5. On a physical Pi Zero 2 W record OS, architecture, compiler, governor, temperature, throttling, renderer, resolution and refresh rate. Run repeated headless tests, then measure SDL3 presentation cadence, missed refreshes, input latency, idle CPU and RSS over a sustained run. Compare warm p95 against the actual refresh interval. Label emulation separately.

# Amber8 changelog

## Unreleased · 1.0.0-dev

- Phase 6.1 introduces the portable umbrella header, geometry helpers, validated style types, typed results and compile-time version information.
- Canvas accepts typed points and rectangles for basic drawing. Existing positional calls remain available during the pre-1.0 migration.
- `make test-api` checks the isolated C++17 consumer, header independence, compile-time rejection and runtime validation.

- Phase 6.2 makes Canvas move-only. Replace implicit copies with `clone()` and recreate views after ownership transfers.
- [CanvasView and partial updates](docs/api/canvas.md) add nested clipping, fixed-capacity update lists and retryable presentation. The SDL showroom uses automatic upload bounds for Spectrum.

See the [guide](docs/api/geometry.md) and [roadmap](docs/ROADMAP.md) for current coverage and the path to the first release candidate.

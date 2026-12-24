# Amber8 1.0.0-rc.5 packages

RC5 adds TrueType typography. Both source bundles require C++17, SDL3 3.2 or later and SDL3_ttf 3.2.2 or later with FreeType and HarfBuzz. See the [migration guide](MIGRATION.md) and [build instructions](USING-AMBER8.md).

## Pick one bundle

- `amber8-core-1.0.0-rc.5.zip` includes the headers, compiled runtime source, embedded font data, licenses, [API reference](API.md) and [status example](../examples/status/main.cpp).
- `amber8-sdl3-1.0.0-rc.5.zip` adds Display and input adapters, the [API contract](RC4-API.md) and [single-frame example](../examples/sdl3/main.cpp). Use this bundle for an SDL3 host such as RNET.

Compare the ZIP's SHA-256 digest with its entry in SHA256SUMS. Extract into a fresh directory. Pin VERSION and REVISION together. Keep LICENSE, fonts/*.txt, reference/LICENSE and reference/REVISION with redistributed code.

## Build a consumer

Compile src/typography.cpp once. Keep src/*.inc beside it. Run from the extracted directory with the development libraries available through pkg-config.

```sh
c++ -std=c++17 -Iinclude $(pkg-config --cflags sdl3-ttf sdl3) -c src/typography.cpp -o type.o
c++ -std=c++17 -Iinclude examples/status/main.cpp type.o $(pkg-config --libs sdl3-ttf sdl3) -o status
./status
```

The status example writes before.ppm and after.ppm. For the SDL3 bundle also check software presentation.

```sh
c++ -std=c++17 -Iinclude examples/sdl3/main.cpp type.o $(pkg-config --cflags --libs sdl3-ttf sdl3) -o frame
SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software ./frame
```

## Verify the candidate

From a clean source commit run `make test-package`. It creates both ZIPs and SHA256SUMS under `build/release/1.0.0-rc.5/`, verifies archive contents, builds both extracted consumers, checks reviewed frames and tests software presentation. Use `make test-package-stage` during development. Stable release validation includes separate physical display and RNET checks.

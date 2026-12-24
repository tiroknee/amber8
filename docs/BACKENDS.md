# Display hosts and optional adapters

The portable library stops at [framebuffer submission](api/canvas.md). Use the [file host](USING-AMBER8.md) first to check drawing independently of device setup. The [partial upload example](api/canvas.md) copies changed scanlines into a persistent destination.

## Implement a host

1. Allocate the source canvas and a persistent destination texture or equivalent. On first use, device loss or recreation request a full upload with `screen.invalidate()`. A window expose can reuse a valid texture.
2. Translate events to [logical input](api/input.md). Compute [Viewport::fit](api/layout.md) from physical output pixels. Account for window density, reject letterbox input and cancel gestures released outside. The application owns focus and clipboard.
3. Repaint dirty content, then upload each rectangle from the correct source offset with full row pitch. Preserve the destination outside the uploaded rectangles. On failure return false to keep the batch pending.
4. Clear the bars, draw with nearest-neighbor sampling into the viewport and present. Move the cursor overlay separately if it is host-rendered. Sleep until input or the next [animation deadline](api/animation.md).

| Environment | Integration |
|---|---|
| SDL3, including Raspberry Pi | The SDL3 adapter uses streaming XRGB8888 with nearest sampling and no texture blending. Automatic prefers GLES2 on the validated original Zero W under KMSDRM. See [renderer trials](RC4-RENDERER.md). Pair the host with its matching core revision. The development checkout provides `make showroom` and `make test-sdl` for dummy/software readback. |
| Browser | Compile the portable C++ with Emscripten. Convert words to RGBA bytes with opaque alpha for ImageData. Reacquire heap views after memory growth. The offline showroom uses `make web`, `make test-web` and `make test-browser`. |
| Other C++17 hosts | Implement synchronous submission. If transferring asynchronously, copy the necessary pixels and bounds to host-owned storage before returning success. |

## SDL3 Display

Use `#include <amber8/sdl3.hpp>` from the SDL3 package. The checkout uses both `-Iinclude` and `-Ibackends`. Link [the text runtime](USING-AMBER8.md) and SDL3. Display ownership remains independent. The [one-frame example](../examples/sdl3/main.cpp) uses the new overload. The older six-argument constructor keeps SDL renderer selection and all manual calls.

1. Construct `amber8::sdl::Display display{"Title", {640,360}, options}` on the video thread. Setup throws on failure. Display holds its own video reference. Keep SDL alive for any other subsystems your app owns. Window and renderer handles are borrowed and can change during recovery.
2. Feed your own polled events to `display.handleEvent(e)`. Check the result. Use `display.translate(e)` for optional logical input and handle any raw events yourself. Dispatch borrowed text immediately. Keep scheduling, simulation and sleeping in the application.
3. At your deadline call `display.present(canvas)`. For filtered output explicitly include `<amber8/effects.hpp>` and use `display.present(effects)`. When `needsRedraw()` is true, resubmit the same source without advancing simulation. Wait for restore when minimized.
4. Only `DisplayStatus::Presented` counts as a submitted frame. A false result has `error()` and an owned `message()`. Deferred and Unchanged are successful outcomes. Pending work survives failed uploads. Automatic presentation retries once, then returns the error.
5. Call `canvas.invalidate(area)` after direct writes. Use one automatic presenter per source. Fully invalidate on handoff, replacing a source in place, or external texture edits. Manual Display uploads and resets already invalidate the automatic copy.

`info()` returns driver and renderer names, fallback, texture settings, sizes, viewport, horizontal scale and optional SDL VSync interval. `stats()` counts successful uploads and presentations including manual calls. Set `collectTimings` before construction for cumulative `uploadNs`, `composeNs` and `presentNs`. Take snapshot differences for intervals. See the [API contract](RC4-API.md) and [M5 results](RC4-DISPLAY.md). The [M7 review](RC4-VALIDATION.md) approved Display and input translation for 1.x source compatibility.

## Experimental opt-ins

- SDL3 event waiting requires the separate `<sdl3/input_wait.hpp>` header.
- [Effects](api/colors.md) and `display.present(effects)` remain experimental. Effects are off by default. Include `amber8/effects.hpp` explicitly.
- See [adaptive goals and runtime configuration](api/animation.md#optional-adaptive-rate). `amber8/adaptive.hpp` also provides `AdaptiveRate(double budgetPct = 25, int refreshHz = 60)`. Pass elapsed milliseconds, CPU milliseconds and completed frames to `observe(elapsedMs,cpuMs,frames)`. Samples below the configured interval (default 2000 ms), negative CPU and zero frames are ignored. Read `fps()` and `budget()`. Use a separate controller per workload.
- `examples/pixelart/pixel_editor.hpp` provides `PixelEditor(Icon initial = {})` for masked 16×16 sprites. Use `press(x,y,erase=false)`, `drag(x,y)`, `endStroke()`, `apply(Command)`, `replace(icon)`, `canUndo()`, `sprite()` and `draw(canvas,style,status={})`. The host handles file commands. The returned sprite reference belongs to the editor.

The optional SDKs, application loop and physical display drivers are separate from the portable headers. See [performance and validation limits](PERFORMANCE.md).

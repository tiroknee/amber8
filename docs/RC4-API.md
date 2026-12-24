# Amber8 1.0.0-rc.4 · Approved API contract

**Supported in the optional SDL3 bundle.** The [M7 review](RC4-VALIDATION.md) approved the documented Display and input translation APIs for 1.x source compatibility under [D74](DECISIONS.md#rc4-rendering-and-display). Core remains independent of SDL. See the [library guide](API.md) and [one-frame example](../examples/sdl3/main.cpp).

## What a game owns

The application owns the Canvas, optional Effects, controls, simulation clock, rendering deadlines and sleep policy. Display owns its SDL video reference, window, renderer, texture, scaling, uploads and presentation. No hidden event loop, worker thread, adaptive controller or frame limiter.

This example presents one frame with the optional Effects integration.

```cpp
#include <amber8/amber8.hpp>
#include <amber8/sdl3.hpp>
#include <amber8/effects.hpp>  // optional and experimental

namespace host = amber8::sdl;
int main() try {
    host::DisplayOptions options;
    options.windowSize = amber8::Size{1280, 720};
    options.scaleMode = host::ScaleMode::Proportional;
    options.allowDownscale = true;

    host::Display display{"Amber8", {640, 360}, options};
    amber8::Canvas canvas{640, 360};
    amber8::Effects effects{canvas};
    canvas.clear(amber8::Color{0x09131e});
    auto result = display.present(effects);
    if (!result) SDL_Log("%s", result.message().c_str());
    return result.status() == host::DisplayStatus::Presented ? 0 : 1;
} catch (const std::exception& error) {
    SDL_Log("%s", error.what());
    return 1;
}
```

For each event polled by the application, call `display.handleEvent(event)`, check its result and optionally use `display.translate(event)`. Keep the raw event for application shortcuts, focus, quit and unmapped keys. Continue updating simulation on its own schedule. At a render deadline, draw and check `display.present(effects)` or `display.present(canvas)`. For exposure alone, resubmit the same source when `needsRedraw()` is true without advancing the simulation or repainting the game. Count only successful presentations as displayed submissions.

## Options and compatibility

Declarations in `amber8::sdl`. Fields apply to the new constructor. Windows remain resizable where the host permits.

```cpp
enum class Renderer { Automatic, SystemDefault, OpenGLES2, OpenGL, Software };
enum class ScaleMode { Integer, Proportional };
enum class VSync { Disabled, Enabled, Adaptive };

struct DisplayOptions {
    std::optional<Size> windowSize{};  // omitted uses logical size in window units
    ScaleMode scaleMode = ScaleMode::Integer;
    bool allowDownscale = false;
    bool highDPI = true;
    bool fullscreen = false;
    Renderer renderer = Renderer::Automatic;
    VSync vsync = VSync::Disabled;
    bool collectTimings = false;
};
```

| Contract | Behavior |
|---|---|
| New construction | `Display(const char* title, Size logical, DisplayOptions options = {})`. Validate positive logical and supplied window dimensions before resource creation. Copy title contents as needed. |
| Existing construction | Preserve `Display(const char*, int w, int h, int scale, bool fullscreen, bool sync)`, initial scaled size, integer fit, logical minimum, high DPI, fullscreen and boolean VSync semantics. This overload uses `Renderer::SystemDefault` for RC3 renderer selection. |
| Existing low-level API | Retain `handle()`, `output()`, `reset()`, `upload()`, `clear()`, `compose()`, zero-argument `present()`, counters, standalone input helpers and prior include paths. Keep throwing behavior and RC3 unsupported VSync handling. Raw handles are borrowed. Reacquire after resource replacement. |
| Lifetime | Acquire one SDL video subsystem reference per Display and balance it on failure or destruction. Destroy texture, renderer and window before release. Support existing SDL initialization and multiple windows. Never call global SDL_Quit. Applications own unrelated subsystems. |

## Operations and outcomes

Member signatures. New recoverable operations return an SDL-specific typed result. Existing `amber8::Result<T>` carries portable data errors and stays unchanged.

```cpp
DisplayResult handleEvent(const SDL_Event&);
std::optional<Event> translate(const SDL_Event&) const;
DisplayResult present(Canvas&);
DisplayResult setTitle(const char*);
DisplayResult setFullscreen(bool);
DisplayResult toggleFullscreen();
DisplayResult setVSync(VSync);
bool fullscreen() const;
bool minimized() const;
bool needsRedraw() const;
DisplayInfo info() const;
DisplayStats stats() const;
```

The supported source overload is `present(Canvas&)`. The experimental `display.present(effects)` call is available with explicit Effects opt-in. The supported umbrella must build without including the Effects implementation. Keep one consistent Display class definition across translation units regardless of include order. Verify both include orders and mixed translation units.

**Failure reporting.** Keep construction exceptional, including invalid sizes, unavailable explicit renderers and unsupported explicit startup sync requests. For default disabled sync, accept an already disabled renderer. Never silently substitute another requested mode. Preserve RC3 construction behavior through the legacy overload.

| Result member | Meaning |
|---|---|
| `explicit operator bool() const` | True for non-error outcomes, including deferral. |
| `status()` | `Applied` for completed changes, `Presented` for a successful submission, `Unchanged` for no work, `Deferred` for minimized or unavailable output, `Failed` for an error. |
| `error()` | Typed category such as invalid size, unsupported mode, window, renderer, texture, upload or presentation failure. None on success. |
| `message()` | Descriptive diagnostic owned by the result, empty on success. No mandatory logging or allocation on normal presentation. |

On runtime VSync failure report the error and actual state. Query confirmed fullscreen state after transitions. Limit automatic recovery to one retry per call, then return failure and leave work pending. Never convert a programming error such as a mismatched source size into an indefinite deferral.

## Window and input

- Use window units for initial size and the logical minimum. With downscaling enabled remove that minimum independently of scale mode. Defer zero-sized outputs.
- Compute one centered, aspect-preserving viewport in output pixels. Integer mode uses the largest whole multiplier that fits, falling back to proportional shrink for an undersized output. Proportional mode fills the limiting dimension and permits fractional scaling. Preserve RC3 integer rounding and nearest sampling. Clear bars to black.
- For 640×360 content on a 1024×768 output, integer bounds are (192, 204, 640, 360) and proportional bounds are (0, 96, 1024, 576). A 320×180 output displays 320×180 when shrinking is permitted.
- Recompute on resize, display, density and fullscreen changes. Use borderless desktop fullscreen with no mode switch. Restore prior window geometry where supported. Report host limitations including fullscreen-only environments.
- Process relevant events for this window without polling, removing or swallowing application events. Exposure and restore request composition. Reset invalidates texture contents. Minimize defers presentation. The application chooses when to service redraws.
- Map window mouse and wheel coordinates and normalized touch coordinates through the same physical viewport. Reject bar presses and out-of-bounds movement. Preserve RC3 cancellation on outside release, device identity, synthetic duplicate filtering, key modifiers, repeat and text lifetime. Preserve standalone translation for manual hosts.

## Presentation and recovery

| Condition | Required behavior |
|---|---|
| First use, changed source or lost texture | Obtain a complete current frame from the supplied source even if pending regions are empty. Never retain a borrowed pixel pointer after return. |
| Clean source and valid texture | Skip upload. If exposed or resized, recompose and present the resident texture. Otherwise return Unchanged. |
| Dirty source | Use clipped regions, merged rectangles or a full upload according to measured call and pixel costs. Preserve source pitch and offsets. No staging framebuffer or per-frame heap allocation. |
| Effects | Use the filtered image for every uploaded pixel, including merged gaps. Expand glow damage by its neighbor radius. Recompute fully after configuration changes or reset when necessary. Disabled effects bypass filtering and need no effects buffer. |
| Failure or deferral | Keep submitted changes available for retry. Preserve writes made during submission. Force full refresh after partial failure if texture validity is uncertain. |
| Manual and automatic calls mixed | Invalidate assumptions about resident pixels after manual uploads or resets. Document the caller's responsibility to invalidate externally edited pixels. |

RC3 `Canvas::present` skips its callback for a clean canvas and consumes a successful batch. Handle exposure outside that callback. Recovery must obtain pixels again from the caller's live source. A single dirty queue cannot track independent consumers. Use one active automatic presenter per source. Simultaneous automatic synchronization across displays is deferred. Require explicit full invalidation when handing that source between displays. Separate canvases can drive concurrent windows.

## Renderer policy and diagnostics

- Automatic prefers GLES2 on the original Zero W with KMSDRM once validated. Fall back to SDL selection if the preferred configuration fails. Keep other platforms on SDL selection until supported by independent measurements. ARM architecture alone does not identify this board.
- SystemDefault delegates selection to SDL. Explicit OpenGLES2, OpenGL and Software must succeed as requested or report failure. Keep texture tuning internal. Compare XRGB8888 and ARGB8888 with streaming and static access. Retain RC3 streaming XRGB8888 absent a measured benefit. Require nearest sampling and disabled texture blending, including when the stored alpha byte is zero.
- `info()` reports video driver, requested and actual renderer, fallback, texture format and access, logical/window/output sizes, viewport, effective scale and actual VSync including unsupported or unknown values. Report actual driver names even outside the request enum.
- `stats()` reports cumulative successful submissions, uploads, uploaded pixels, full and partial uploads and recoveries. Use 64-bit cumulative counters enabled by default. Only `collectTimings = true` enables cumulative upload and presentation durations in nanoseconds. Applications compute intervals and averages. Keep no sample history. Disabled timing makes no clock calls and reports unavailable durations. No overlays. Submission time cannot establish panel cadence.

## Portable rendering and packaging

Keep Canvas signatures and packed assets unchanged. Choose the scalar or table path by clipped area. Preserve opaque fast paths, no-op opacity, stride, invalidation and the exact RC3 per-channel rounding at every blend. Benchmark 768-byte and 3,072-byte local tables including construction and stack cost. No persistent Canvas storage. Measure repeated-color reuse separately. Prototype combined passes only with preserved draw order and intermediate rounding. A new public operation requires separate approval.

Ship Core without SDL, and SDL3 with matching Core plus `<amber8/sdl3.hpp>` for Display and input translation. Retain existing backend paths. Effects, AdaptiveRate and event waiting remain experimental opt-ins. Display and input translation are supported through 1.x.

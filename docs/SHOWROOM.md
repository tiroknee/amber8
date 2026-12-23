# Amber8 showroom

Run commands from the repository root. See the [library guide](API.md) for fonts and sprites.

## Native SDL3 showroom

Install a C++17 compiler, Make, pkg-config and SDL 3.2 or newer development files (Debian 13 has libsdl3-dev). The optional backend lives in backends/sdl3. The header-only core, native baseline tests and browser builds remain independent of SDL. For a custom installation set SDL_CFLAGS and SDL_LIBS and make the runtime library available to the loader.

    make sdl3
    ./build/native/showroom --2x
    ./build/native/showroom --fullscreen

Use make showroom for a resizable 640×360 window. F11 toggles fullscreen. The display uses nearest-neighbor integer scaling and centered black bars, falling back to proportional shrinking only below the logical size. Interactive mode requests VSync unless --no-vsync is supplied.

| Keys | Operation |
|---|---|
| 1–6 | Receiver, widgets, frozen text, font, symbol atlas, pixel art |
| 7 | Start a 15-second spectrum sweep, initially in Auto mode |
| 8 | Open [Sound Rescue](../examples/rescue/README.md) in the native showroom |
| 0 | Open the station directory |
| 9 or E in Pixel art | Open the 16×16 pixel editor |
| A in Spectrum | Recalibrate Auto mode |
| Left, Right / Space in Spectrum | Switch to manual rates (5, 15, 30 FPS) and restart / replay |
| Arrows, Tab, Shift+Tab, Home, End | Move focus in receiver and widgets |
| Enter, Space | Activate, adjust or mute |
| T | Cycle the palette except on the frozen text scene |
| R | Reading-font comparison (outside the editor and directory text field) |
| Up, Down | Resize both Regular and Bold samples on the font scene |
| C | Toggle a crosshair that tracks the mouse without uploading pixels |
| F9 | Blank once, then consume the first key or mouse button to wake |
| Escape, Q | Exit while awake |

The native host and browser share examples/showroom/show.cpp. The radio demo and experimental RNET codec are in examples/radio. Pixel artwork is in examples/pixelart. Search, copy, custom text input and the browser sprite controls live in examples/showroom/web. F9 is application blanking. Physical HDMI power control is outside the SDL adapter.

See the [physical Zero W regression](ZERO-W-REGRESSION.md) for the latest deployment evidence.

### E Ink preview and tonal policy

Press **T** in the native showroom or select **E Ink** in the browser theme controls. The receiver, widgets, directory, font, symbols, pixel art, editor and spectrum use a neutral white-paper/black-ink style in this mode. The fixed Phosphor reference, original theme role colors and RGB game are deliberate compatibility exceptions; existing packed icon editing remains eight-level for asset compatibility. The pixel-art comparison shows four panels of the same 4-bit source quantized to 2, 4, 8 or 16 tones. Each panel has its own swatch row. The existing editor intentionally retains the old three-bit saved-icon format. The spectrum uses the 16-tone ramp.

The default design target for new themed interfaces is 16 discrete tones of a single hue (4-bit grayscale for E Ink), with meaning preserved in black-and-white. The aim is readable static pages and low-update displays: favor readable contrast, explicit page changes and dirty-region updates; don't rely on continuous animation, color-only indicators or blinking notifications. The E Ink preview checks neutral tones on an LCD/browser, not the panel's refresh latency, ghosting, controller waveforms or actual power use. The app owns redraw cadence and its notification policy; no E Ink hardware driver is provided.

### Reading-font comparison

Press **R** in the native showroom or choose **Reading** (`#reading`) in the browser. The upper specimens compare the native ANAKRON 8×12 monospace bitmap candidate at 2× (16×24 cell) and the proportional 19px Atkinson Hyperlegible Next Regular atlas. Both have a 10px lowercase x-height at the displayed logical size and share 28px line spacing. The lower strip compares native 8×12 and the existing 5×7 at 1×. Keep the latter for compact status text; the larger terminal cell is the intended normal interface target, not a replacement of the existing built-in font. Atkinson remains the reading face, with its natural advances. Source revisions and licenses are pinned in [the font attribution](../examples/showroom/reading/README.md). The ANAKRON specimen is an exact one-bit strike and integer magnification; the reading specimen uses pre-generated 4-bit coverage with separate integer bearings and advances. Both examples are ASCII-only; neither is a stable font-loading, international text or book-layout API. No runtime font engine or font files are needed. Compare at the same physical display scale and verify the chosen face at the target display resolution.

### Station directory

Press **0** in SDL or choose **Directory** in the browser (`#directory`). The 24 synthetic stations and activity samples are local fixtures. No radio, network or stored contacts are involved.

- Press **Enter** or click the search box. Type `lake` for three matches. Add `x` to see an empty list. Backspace restores the matches. Control+A followed by Delete clears the filter. Enter or Escape leaves the field, retaining the query. While editing, scene shortcuts such as Q and T are text.
- Up, Down, Home and End select a station. A primary press on a row also selects it. The left scrollbar follows the visible rows. Selecting a different station resets its history to the top.
- Page Up and Page Down scroll the activity log five lines. Scroll over a panel to move one row, or tap the upper or lower half of the log to page. Try all four themes.

The [shared screen](../examples/showroom/directory.hpp) uses TextInput, a ListView borrowing its filtered station provider, ScrollView for the log, and separate Scrollbar indicators. The cursor stays visible while editing so this example can idle without a blink timer.

### Native pixel editor

Run `./build/native/showroom --editor --2x` after `make sdl3`, or press **9**. Amber8 draws the editor directly on its 640×360 canvas. Custom icons remain separate from the font.

Drag to paint, right-drag to erase and click a shade to select it. The keyboard controls are arrows to move, Space to paint, X to erase and Tab or Shift+Tab to cycle shades. U undoes a stroke, N clears the grid and R restores the star. Press 6 to compare the current icon at four bit depths and E to resume editing.

S saves one 128-byte raw masked editor project (separate from headered v2 assets) to `icon.a8` and L loads it. H exports `icon.hpp` with a C++17 RGB `mySprite` in the current theme. The header contains a standalone sprite definition. Both files use the SDL preference directory for tiroknee/Amber8. The console reports each saved path. Saving or exporting again replaces the corresponding file. Save before quitting.

The portable component in `examples/pixelart/pixel_editor.hpp` accepts logical coordinates and commands. The SDL3 host handles window scaling, shortcuts and file access.

### Sound Rescue

Run `make rescue` or press **8** in the native showroom. Press **1**, **Enter**, then hold **W** to take off in Free Play. Fly with WASD, hold Shift to boost, and hold Space to lower the basket. Release Space to lift. Esc pauses, Enter resumes, and Esc from pause or mode selection returns to the showroom or exits standalone play. See the [flight guide and performance tests](../examples/rescue/README.md).

### Adaptive playback on native SDL3

Press **7** for Spectrum. Auto starts at 5 FPS and uses 25% of one core as its default CPU target. The current Zero W test service overrides it with `--cpu-budget 50`. Space replays with the last selection. **A** starts fresh. Left and Right select fixed rates outside the budget. The browser retains manual rates because its host does not supply process CPU time.

    ./build/native/showroom --fullscreen --adaptive-check --cpu-budget 25
    SDL_VIDEO_DRIVER=kmsdrm ./build/native/showroom --fullscreen --input-wait --adaptive-check --cpu-budget 25

Run the second command on an available Pi console. Leave the screen visible and input untouched. The check prints JSON lines for one learning sweep, two follow-up sweeps and idle. The 15-second timeline stays fixed. Presents include both endpoints. Compare CPU and frame counts for the follow-up sweeps after the rate settles. The ordinary --animation-check still tests fixed rates.

Native Spectrum redraws and uploads changed regions by default. Pass `--full` to reproduce the full-frame path. Other scenes and the browser retain full uploads. To compare both budgets with the same binary on a free Pi console, run

    mkdir -p build/logs
    for budget in 25 50; do
      for mode in full partial; do
        SDL_VIDEO_DRIVER=kmsdrm ./build/native/showroom --fullscreen --input-wait --adaptive-check --cpu-budget "$budget" --"$mode" > "build/logs/$mode-$budget.jsonl"
      done
    done

Each sweep reports `uploaded_pixels`, the sum of texture rectangle areas passed to SDL. See [Zero W results](ARCHITECTURE.md#partial-spectrum-updates-on-the-zero-w).

The [controller](../include/amber8/adaptive.hpp) consumes elapsed wall time, process CPU time and completed frame intervals. The host samples on the first frame at or beyond the configured interval. Spectrum and Sound Rescue keep the 2000 ms default. The controller estimates a whole-number rate assuming locally proportional cost, reserving 3% of the budget when raising it. It lowers the rate on overspend and reduces the rate after missing over 3% of scheduled frames beyond one frame of tolerance. RC2 probes for recovery after delivery improves. Press A to restart calibration. Rates range from 1 FPS to the lower of 60 and the rounded reported refresh rate (60 if unknown). The budget accepts integer percentages from 1 to 100. It is a feedback target. Startup, load changes and even the minimum rate can exceed it. GPU time and compositor CPU are outside the process measurement.

### Scheduled playback

Select Spectrum in the browser (`#spectrum`) or press 7 in the native showroom. The rate label shows the requested rate. Space replays, as does tapping the browser canvas. Selecting another scene cancels the scan. The native host suppresses draws while hidden or blanked. Elapsed time continues so wake resumes at the current position or the final frame.

Include `<amber8/animation.hpp>` for the portable scheduler. Call `start(nowMs, fps, durationMs)` with monotonic milliseconds and a rate from 1 to 1000. Call `tick(nowMs, positionMs)` to consume the first frame immediately. Draw only when it returns true. Use `waitMs(nowMs)` as the maximum input wait, taking the earliest active deadline when combining animations. Zero means due and -1 means inactive. Late calls skip obsolete samples. The last tick delivers the exact duration then goes idle. Call `stop()` to cancel.

On a free Pi console, leave input untouched during the 55-second trial.

    SDL_VIDEO_DRIVER=kmsdrm ./build/native/showroom --fullscreen --input-wait --animation-check

Each JSON line reports the target, elapsed milliseconds, SDL presents and process CPU percentage of one core. The trial includes five seconds idle on Receiver, three complete sweeps at increasing rates, then five seconds idle on the final frame. Playback uses the interactive VSync request. Pass `--full` to reproduce the original full redraw and upload trial. The frame count includes both endpoints. Physical refresh and input latency require separate tests.

### Testing and performance

    make test-sdl
    ./build/native/showroom --test
    ./build/native/showroom --idle-check
    make benchmark-sdl

The first command uses SDL's dummy software driver. The second exercises a real window with resize, fullscreen and renderer readback. Use a desktop that accommodates 1366×768 for the resize test. Tests inject app events, compare RGB output including letterboxing and count idle, wake, overlay and reset work. The normal event loop blocks in SDL_WaitEvent. The idle check uses a timed wait over three seconds after a half-second settling period. Leave the window undisturbed.

The benchmark requests VSync off, advances the receiver selection 30 times to warm up, then times 300 iterations. build/benchmarks/sdl.json records wall times for drawing, texture update, composition and SDL_RenderPresent. SDL may defer work until presentation. Pipeline throughput excludes event pumping and does not measure physical refresh or input latency. On Linux RSS includes the windowing stack. benchmarks/results/sdl-cloud.json records an x86-64 virtual X11 run with SDL_RENDER_DRIVER=software and two SDL_FRAMEBUFFER_ACCELERATION settings.

### Pi Zero 2 W validation pending

On a local Raspberry Pi OS Lite console with SDL3 KMSDRM support and an available DRM device, try

    SDL_VIDEO_DRIVER=kmsdrm ./build/native/showroom --fullscreen

Check output geometry and fullscreen input. Repeat --idle-check and --benchmark with --fullscreen. Log renderer, refresh, temperature and throttling. Compare software with SDL_FRAMEBUFFER_ACCELERATION=0 to the available accelerated renderer. Measure physical refresh cadence, input latency, hardware standby and sustained memory on the Pi before assessing the 60 Hz, 30 FPS sustained, 2% idle CPU and 32 MiB goals.

## Interactive showroom

Run `make web` with Emscripten 4.0.15 on PATH and Python 3. The resulting build/web/index.html embeds the C++17 WASM renderer and license. It needs no network or external assets. Open in a local browser or serve only the web directory on loopback with `python3 -m http.server 3000 --bind 127.0.0.1 --directory build/web`.

Choose Receiver, Widgets, Reference, Bitmap text or Symbols. Open #font to compare Regular and Bold with the same 24-character sample at 1× through 4×. Click the display to focus it. Arrows and Home/End select controls, Enter activates them and Space toggles a channel in Widgets. Escape releases focus and Tab visits page controls. Click a receiver command or widget row to activate it directly. Phosphor, Amber and Ice apply to the receiver, widgets and font specimen. The Reference fixture keeps its reference colors. Hover or tap to inspect RGB values. Save PNG exports the original 640×360 pixels.

The footer counts successful WASM draws and requestAnimationFrame canvas writes separately. Multiple inputs can share one canvas write. Idle pages schedule no continuous loop. Last render time covers the WASM call only. Browser timer precision varies. Neither counter measures monitor refreshes or Pi throughput.

## Receiver demo

Run `make demo` on a desktop with Python 3 and Tk. The optional Tk window forwards keys to a persistent C++ process. All drawing and state changes happen in C++. Frequencies and levels are synthetic.

- Arrows and Tab move focus with wraparound. Shift+Tab reverses it. Home and End jump to the first and last enabled entries.
- Enter or Space activates Tune, Monitor, Theme or Reset. Tune cycles three channels. Reset restores the receiver defaults while preserving focus. Escape exits.
- Headless capture works with `make build/native/receiver` followed by `./build/native/receiver Right Right Return > build/native/amber.ppm`.

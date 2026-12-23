# Sound Rescue for Amber8

Launch with `make rescue` or press **8** in the native SDL showroom. Standalone Escape exits from the menu. In the showroom it returns to Receiver. The browser build does not include the game.

## First flight

1. Select **1** for Free Play or **2** for Arcade, then press **Enter**. Free Play lets you practice without crashes or timers.
2. Hold **W** to lift off from Seattle. Fly west with **A**, east with **D**, descend with **S**, and use either **Shift** to boost. Release movement keys to hover.
3. Hover near a swimmer and hold **Space** to lower the basket. Release to reel them in. Avoid sharp reversals and sudden boosts while carrying a rider.
4. Take up to six people to Seattle or Suquamish. Retract the line, center over **H**, slow down and descend. Wait until everyone reaches shelter.

**Esc** pauses. **Enter** resumes or retries. **M** from pause or mission summary returns to mode selection. Losing focus or leaving flight controls idle for a minute pauses play. **Tab** opens scores from mode selection or the summary. Enter three initials and press Enter to save a qualifying Arcade score. The SDL preferences directory for Amber8/SoundRescue holds a separate scores file.

Each sortie has 24 people. In Arcade, avoid vessels, hard landings and birds. A crash or three lost survivors ends the mission. **1–6** preview lighting during a flight, **V** cycles simulated weather and **0** resets previews. No live weather, calendar, GPIO, network or clock settings are required.

## Port boundary

The original game, coast, Seattle scene, weather, bird motion and mode controls are adapted from tiroknee's MIT-licensed Phosphor at [the recorded revision](REVISION). Keep [LICENSE](LICENSE) and REVISION with this example. The source files were rescue.hpp, rescue_coast.hpp, lake.hpp, effects.hpp, living.hpp and lakeside.hpp. The executable builds independently of the Phosphor checkout and the frozen reference. Only the comparison tests require the reference.

Amber8 Canvas supplies rectangles, blending, pixel storage and bitmap text. The game keeps its original colors and caches the current sky's panorama. A read-only PixelView supplies the camera rectangle to Canvas::blit. The native host uses the showroom's SDL input wait, display, clock-driven animation and CPU controller. It leaves out clock-wide glow and scanlines. Active flight advances independently of rendering, subdividing long intervals into at most 100 ms before the original physics substeps. Menus and pause wait for input.

Active flight targets 85% of one CPU core, up to 60 FPS. This is a soft target. Use `--game-cpu-budget 50` to reproduce the earlier baseline. The separate `--cpu-budget` controls showroom animation and stays at 50% on the test Pi. Pausing or leaving flight stops the game timer.

## Reproduce

    make test test-sdl
    make benchmark-rescue
    ./build/native/showroom --rescue-check --partial
    ./build/native/showroom --rescue-check --game-cpu-budget 50 --partial
    ./build/native/showroom --rescue-check --game-cpu-budget 50 --full

The headless pair alternates draw order for 300 fixed flight frames after 30 warmups, checks every pixel, and writes build/benchmarks/rescue.ppm and build/benchmarks/rescue-pair.jsonl. It excludes physics, clock effects and presentation from timings. The test suite also checks six lighting/weather combinations, moving birds, the winch and controls. It does not prove every mission is completable.

For a free Pi console prefix the display commands with `SDL_VIDEO_DRIVER=kmsdrm` and append `--fullscreen --input-wait`. Avoid keyboard input during the test. The display check uses a seeded Free Play flight at clear dusk. It warms the landscape, then samples hover and westward flight separately. Each has a 10-second learning period (sample 0) followed by 10 seconds of continued adaptation (sample 1). Results give process CPU as a percent of one core, texture upload area as a percent of full frames, and SDL submissions per second. This does not measure panel refreshes or physical input latency. In partial mode each frame is redrawn to an alternate canvas. The host compares 12-row bands against the last submission while stationary and bypasses comparison when the panorama scrolls.

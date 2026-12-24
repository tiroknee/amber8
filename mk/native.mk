build/native/run: benchmarks/reference.cpp $(wildcard reference/core/*.hpp) reference/REVISION Makefile mk/native.mk
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -std=c++17 -ffp-contract=off -Ireference/core benchmarks/reference.cpp -o $@

test: build/native/test-eink build/native/test-widgets build/native/test-input build/native/test-sprites build/native/test-typography build/native/test-graphics build/native/test-views build/native/test-rescue build/native/test-spectrum build/native/test-animation build/native/test-bitmap build/native/test-menu build/native/receiver verify build/native/run build/native/frame build/native/test-core
	@PYTHONPATH=. python3 -B tests/core/convert_sprite.py
	@./build/native/test-sprites > build/native/sprites.rgb
	@./build/native/test-input > build/native/input.txt
	@./build/native/test-widgets > build/native/widgets.rgb
	@./build/native/test-typography > build/native/typography.rgb
	@./build/native/test-graphics > build/native/graphics.rgb
	@./build/native/test-views
	@./build/native/test-animation
	@./build/native/test-spectrum
	@./build/native/test-eink
	@./build/native/test-rescue
	@./build/native/test-core
	@./build/native/test-bitmap
	@./build/native/test-menu
	@./build/native/receiver Right Right Return > build/native/amber.ppm
	@./build/native/frame > build/native/amber8.ppm
	@cmp baseline/text.ppm build/native/amber8.ppm
	@./build/native/run test
	@for scene in text menu redraw; do cmp baseline/$$scene.ppm build/native/$$scene.ppm || exit 1; done
	@echo "Frames and idle checks passed"

build/native/frame: examples/radio/frame.cpp $(radio_headers) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

build/native/test-core: tests/core/core.cpp $(art_headers) $(radio_headers) $(headers) $(wildcard reference/core/*.hpp) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -Ireference/core $< -o $@ $(type_link)

build/native/test-menu: tests/core/menu.cpp $(radio_headers) $(headers) $(wildcard reference/core/*.hpp) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -Ireference/core $< -o $@ $(type_link)

build/native/receiver: examples/radio/receiver.cpp $(radio_headers) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

.PHONY: demo
demo: build/native/receiver
	python3 examples/radio/live.py

build/native/test-bitmap: tests/examples/bitmap.cpp examples/radio/rnet_bitmap.hpp $(art_headers) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

build/native/test-spectrum: tests/examples/spectrum.cpp examples/radio/styles.hpp examples/showroom/spectrum.hpp examples/showroom/show.hpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

build/native/test-rescue: tests/examples/rescue.cpp $(rescue_headers) $(headers) $(wildcard reference/core/*.hpp) $(type_native)
	@mkdir -p $(@D)
	@cmp reference/REVISION examples/rescue/REVISION
	@cmp reference/LICENSE examples/rescue/LICENSE
	$(CXX) $(flags) -ffp-contract=off -Ireference/core $< -o $@ $(type_link)

build/native/test-animation: tests/core/animation.cpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

ifeq ($(shell uname),Darwin)
ifeq ($(shell command -v pkg-config),)
sdlprefix := $(shell brew --prefix sdl3)
SDL_CFLAGS ?= -I$(sdlprefix)/include
SDL_LIBS ?= -L$(sdlprefix)/lib -lSDL3
endif
endif
SDL_CFLAGS ?= $(shell pkg-config --cflags sdl3)
SDL_LIBS ?= $(shell pkg-config --libs sdl3)
.PHONY: sdl3 showroom test-sdl benchmark-sdl
sdl3: build/native/showroom
showroom: sdl3
	./build/native/showroom

build/native/showroom: $(rescue_headers) examples/rescue/host.cpp examples/showroom/native/editor_host.hpp examples/showroom/native/main.cpp $(showroom_src) $(wildcard backends/sdl3/*.hpp) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -Ibackends $(SDL_CFLAGS) examples/showroom/native/main.cpp examples/showroom/show.cpp examples/rescue/host.cpp -o $@ $(type_link)
test-sdl: sdl3 build/native/test-renderer build/native/test-display build/native/test-recovery
	SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software ./build/native/showroom --test
	SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software ./build/native/test-renderer
	SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software ./build/native/test-display
	SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software ./build/native/test-recovery

.PHONY: rescue
rescue: build/native/showroom
	./build/native/showroom --rescue

.PHONY: test-api
test: test-api
test-api: $(type_native)
	@mkdir -p build/native
	python3 tests/core/api.py "$(CXX)" "$(CXXFLAGS)" "$(abspath $(type_native)) $(type_deps)"

build/native/test-views: tests/core/views.cpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

build/native/test-graphics: tests/core/graphics.cpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

build/native/test-sprites: tests/core/sprites.cpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)


build/native/test-input: tests/core/input.cpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)


build/native/test-widgets: tests/core/widgets.cpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)


build/native/test-typography: tests/core/typography.cpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

# Shared showroom E Ink palette regression, independent of SDL.
build/native/test-eink: tests/examples/eink.cpp $(showroom_src) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) tests/examples/eink.cpp examples/showroom/show.cpp -o $@ $(type_link)

build/native/test-renderer: tests/sdl3/renderer.cpp $(wildcard backends/sdl3/*.hpp) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -Ibackends $(SDL_CFLAGS) $< -o $@ $(type_link)

build/native/test-display: tests/sdl3/display.cpp tests/sdl3/effects-first.cpp tests/sdl3/plain.cpp
build/native/test-recovery: tests/sdl3/recovery.cpp
build/native/test-display build/native/test-recovery: backends/amber8/sdl3.hpp $(wildcard backends/sdl3/*.hpp) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -Ibackends $(SDL_CFLAGS) $(filter %.cpp,$^) -o $@ $(type_link)

.PHONY: test-sdl-desktop test-sdl-headers
test-sdl-desktop: build/native/test-desktop
	./build/native/test-desktop

build/native/test-desktop: tests/sdl3/desktop.cpp backends/amber8/sdl3.hpp $(wildcard backends/sdl3/*.hpp) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -Ibackends $(SDL_CFLAGS) $< -o $@ $(type_link)

test-sdl: test-sdl-headers
test-sdl-headers:
	@for header in amber8/sdl3.hpp $(patsubst backends/%,%,$(wildcard backends/sdl3/*.hpp)); do \
		printf '#include <%s>\n' "$$header" | $(CXX) $(flags) -Ibackends $(SDL_CFLAGS) -x c++ -fsyntax-only - || exit 1; \
	done

build/native/test-typeface: tests/core/typeface.cpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)
.PHONY: test-typeface
test: test-typeface
test-typeface: build/native/test-typeface
	./$< > build/native/typeface.rgb

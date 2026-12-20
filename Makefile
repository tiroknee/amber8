CXXFLAGS ?= -O2
.PHONY: test benchmark verify
verify:
	@sha256sum --quiet -c reference/SHA256SUMS

build/run: main.cpp $(wildcard reference/core/*.hpp) reference/REVISION Makefile
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -std=c++17 -ffp-contract=off -Ireference/core main.cpp -o $@

test: build/test-rescue build/test-spectrum build/animation build/bitmap build/menu build/receiver verify build/run build/frame build/core
	@./build/animation
	@./build/test-spectrum
	@./build/test-rescue
	@./build/core
	@./build/bitmap
	@./build/menu
	@./build/receiver Right Right Return > build/amber.ppm
	@./build/frame > build/amber8.ppm
	@cmp baseline/text.ppm build/amber8.ppm
	@./build/run test
	@for scene in text menu redraw; do cmp baseline/$$scene.ppm build/$$scene.ppm || exit 1; done
	@echo "Frames and idle checks passed"

benchmark: build/widgets verify build/run build/amber8 build/phosphor
	@./build/widgets > build/widgets.json
	@echo Receiver && cat build/widgets.json
	@./build/amber8 > build/amber8.json
	@./build/phosphor > build/phosphor.json
	@echo Amber8 && cat build/amber8.json
	@echo Phosphor && cat build/phosphor.json
	@./build/run benchmark > build/results.json
	@cat build/results.json

headers = $(wildcard include/amber8/*.hpp) examples/radio/rnet.hpp examples/radio/receiver.hpp Makefile
flags = $(CXXFLAGS) -std=c++17 -Iinclude
build/frame: examples/radio/frame.cpp $(headers)
	@mkdir -p build
	$(CXX) $(flags) $< -o $@

build/core: tests/core.cpp $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p build
	$(CXX) $(flags) -Ireference/core $< -o $@

build/amber8 build/phosphor: benchmarks/text.cpp $(headers) reference/core/lake.hpp
	@mkdir -p build
	$(CXX) $(flags) $(if $(filter build/phosphor,$@),-DPHOSPHOR -Ireference/core) $< -o $@

build/menu: tests/menu.cpp $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p build
	$(CXX) $(flags) -Ireference/core $< -o $@

build/receiver: examples/radio/receiver.cpp $(headers)
	@mkdir -p build
	$(CXX) $(flags) $< -o $@

.PHONY: demo
demo: build/receiver
	python3 examples/radio/live.py

build/widgets: benchmarks/text.cpp $(headers)
	@mkdir -p build
	$(CXX) $(flags) -DRECEIVER $< -o $@

EMXX ?= em++
webflags = -std=c++17 -O2 -Iinclude -sMODULARIZE -sEXPORT_NAME=Amber8 -sSINGLE_FILE -sEXPORTED_FUNCTIONS=_step,_palette,_selected,_setSample,_setSprite,_swatch,_initialSprite,_playScan,_scanWait,_advanceScan,_stopScan -sEXPORTED_RUNTIME_METHODS=HEAPU32,ccall --no-entry
.PHONY: web test-web test-browser
build/show.js: examples/showroom/show.cpp examples/showroom/show.hpp examples/showroom/spectrum.hpp examples/pixelart/comparison.hpp examples/pixelart/art.hpp $(headers)
	@mkdir -p build
	$(EMXX) $(webflags) $< -o $@

build/oracle.js: examples/showroom/show.cpp examples/showroom/show.hpp examples/showroom/spectrum.hpp examples/pixelart/comparison.hpp examples/pixelart/art.hpp $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p build
	$(EMXX) $(webflags) -DORACLE -Ireference/core $< -o $@

build/native: examples/showroom/show.cpp examples/showroom/show.hpp examples/showroom/spectrum.hpp examples/pixelart/comparison.hpp examples/pixelart/art.hpp $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p build
	$(CXX) $(flags) -ffp-contract=off -DORACLE -Ireference/core $< -o $@

test-web: verify build/native build/show.js build/oracle.js backends/wasm/parity.cjs
	TZ=UTC node backends/wasm/parity.cjs

web: build/index.html
build/logo.path: tools/logo.cpp include/amber8/font.hpp
	@mkdir -p build
	$(CXX) $(flags) $< -o build/logo
	./build/logo > $@

build/index.html: build/show.js build/logo.path backends/wasm/index.html backends/wasm/symbols.json include/amber8/LICENSE
	python3 -c 'from pathlib import Path as P; P("$@").write_text(P("backends/wasm/index.html").read_text().replace("GLYPH_EIGHT", P("build/logo.path").read_text()).replace("/*CATALOG*/",P("backends/wasm/symbols.json").read_text()).replace("/*ENGINE*/",P("$<").read_text()).replace("<!--LICENSE-->", "<!--"+P("include/amber8/LICENSE").read_text()+"-->"))'

test-browser: web
	python3 backends/wasm/browser.py
	@for bits in 1 2 3; do $(CXX) $(flags) -Ibuild -DEXPORT_BITS=$$bits tests/export.cpp -o build/check-export && ./build/check-export || exit 1; done
	@echo "Packed sprite exports verified at all three depths"

build/bitmap: tests/bitmap.cpp examples/radio/rnet_bitmap.hpp $(headers)
	@mkdir -p build
	$(CXX) $(flags) $< -o $@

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
sdl3: build/showroom
showroom: sdl3
	./build/showroom
rescue_headers = $(wildcard examples/rescue/*.hpp) examples/rescue/REVISION examples/rescue/LICENSE
build/showroom: $(rescue_headers) examples/rescue/host.cpp examples/showroom/main.cpp examples/showroom/show.cpp examples/showroom/show.hpp examples/showroom/spectrum.hpp examples/pixelart/comparison.hpp examples/pixelart/art.hpp backends/sdl3/display.hpp backends/sdl3/input_wait.hpp $(headers)
	@mkdir -p build
	$(CXX) $(flags) -Ibackends $(SDL_CFLAGS) examples/showroom/main.cpp examples/showroom/show.cpp examples/rescue/host.cpp -o $@ $(SDL_LIBS)
test-sdl: sdl3
	SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software ./build/showroom --test
benchmark-sdl: sdl3
	@./build/showroom --benchmark > build/sdl.json
	@cat build/sdl.json

compare = benchmarks/compare
compare_src = $(compare)/run.cpp $(compare)/scene.hpp $(compare)/renderer.hpp $(headers)
compare_flags = -O2 -std=c++17 -Iinclude -pthread $(if $(filter Darwin,$(shell uname)),-Wl$(comma)-dead_strip,-Wl$(comma)--gc-sections)
comma := ,
build/lv.a: $(compare)/lvgl.sh
	@mkdir -p build
	sh $<
build/cmp-amber build/cmp-spans: $(compare_src)
	@mkdir -p build
	$(CXX) $(compare_flags) $(if $(filter build/cmp-amber,$@),-DNATIVE_TEXT) $< -o $@
build/cmp-sdl: $(compare_src)
	@mkdir -p build
	$(CXX) $(compare_flags) -DRAW_SDL $(SDL_CFLAGS) $< -o $@ $(SDL_LIBS)
build/cmp-lvgl: $(compare_src) build/lv.a
	$(CXX) $(compare_flags) -DLV_SW -DLV_CONF_SKIP -DLV_COLOR_DEPTH=32 -Ibuild/lvgl-9.2.2 $< build/lv.a -o $@

ENGINES ?= amber spans sdl lvgl
.PHONY: benchmark-compare benchmark-pi report
benchmark-compare: $(addprefix build/cmp-,$(ENGINES))
	python3 $(compare)/measure.py $(ENGINES)
report:
	python3 $(compare)/report.py
benchmark-pi:
	sh $(compare)/pi.sh

build/animation: tests/animation.cpp $(headers)
	@mkdir -p build
	$(CXX) $(flags) $< -o $@

build/test-spectrum: tests/spectrum.cpp examples/showroom/spectrum.hpp examples/showroom/show.hpp $(headers)
	@mkdir -p build
	$(CXX) $(flags) $< -o $@

build/test-rescue: tests/rescue.cpp $(rescue_headers) $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p build
	@cmp reference/REVISION examples/rescue/REVISION
	@cmp reference/LICENSE examples/rescue/LICENSE
	$(CXX) $(flags) -ffp-contract=off -Ireference/core $< -o $@

.PHONY: rescue
rescue: build/showroom
	./build/showroom --rescue

.PHONY: benchmark-rescue
benchmark-rescue: verify build/rescue-pair
	./build/rescue-pair build/rescue.ppm > build/rescue-pair.jsonl
	@cat build/rescue-pair.jsonl

build/rescue-pair: benchmarks/rescue.cpp $(rescue_headers) $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p build
	$(CXX) $(flags) -ffp-contract=off -Ireference/core $< -o $@

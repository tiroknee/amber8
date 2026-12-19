CXXFLAGS ?= -O2
.PHONY: test benchmark verify
verify:
	@sha256sum --quiet -c reference/SHA256SUMS

build/run: main.cpp $(wildcard reference/core/*.hpp) reference/REVISION Makefile
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -std=c++17 -Ireference/core main.cpp -o $@

test: build/bitmap build/menu build/receiver verify build/run build/frame build/core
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

headers = $(wildcard include/amber8/*.hpp) examples/rnet.hpp examples/receiver.hpp Makefile
flags = $(CXXFLAGS) -std=c++17 -Iinclude
build/frame: examples/frame.cpp $(headers)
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

build/receiver: examples/receiver.cpp $(headers)
	@mkdir -p build
	$(CXX) $(flags) $< -o $@

.PHONY: demo
demo: build/receiver
	python3 examples/live.py

build/widgets: benchmarks/text.cpp $(headers)
	@mkdir -p build
	$(CXX) $(flags) -DRECEIVER $< -o $@

EMXX ?= em++
webflags = -std=c++17 -O2 -Iinclude -sMODULARIZE -sEXPORT_NAME=Amber8 -sSINGLE_FILE -sEXPORTED_FUNCTIONS=_step,_palette,_selected,_setSample,_setSprite,_swatch,_initialSprite -sEXPORTED_RUNTIME_METHODS=HEAPU32,ccall --no-entry
.PHONY: web test-web test-browser
build/show.js: web/show.cpp web/art.hpp examples/art.hpp $(headers)
	@mkdir -p build
	$(EMXX) $(webflags) $< -o $@

build/oracle.js: web/show.cpp web/art.hpp examples/art.hpp $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p build
	$(EMXX) $(webflags) -DORACLE -Ireference/core $< -o $@

build/native: web/show.cpp web/art.hpp examples/art.hpp $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p build
	$(CXX) $(flags) -DORACLE -Ireference/core $< -o $@

test-web: verify build/native build/show.js build/oracle.js web/parity.cjs
	TZ=UTC node web/parity.cjs

web: build/index.html
build/index.html: build/show.js web/index.html web/symbols.json include/amber8/LICENSE
	python3 -c 'from pathlib import Path as P; P("$@").write_text(P("web/index.html").read_text().replace("/*CATALOG*/",P("web/symbols.json").read_text()).replace("/*ENGINE*/",P("$<").read_text()).replace("<!--LICENSE-->", "<!--"+P("include/amber8/LICENSE").read_text()+"-->"))'

test-browser: web
	python3 web/browser.py
	@for bits in 1 2 3; do $(CXX) $(flags) -Ibuild -DEXPORT_BITS=$$bits tests/export.cpp -o build/check-export && ./build/check-export || exit 1; done
	@echo "Packed sprite exports verified at all three depths"

build/bitmap: tests/bitmap.cpp examples/rnet_bitmap.hpp $(headers)
	@mkdir -p build
	$(CXX) $(flags) $< -o $@

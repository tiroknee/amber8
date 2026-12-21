EMXX ?= em++
BROWSER_PYTHON ?= $(if $(wildcard build/toolchains/browser/bin/python),build/toolchains/browser/bin/python,python3)
webflags = -std=c++17 -O2 -Iinclude -sMODULARIZE -sEXPORT_NAME=Amber8 -sSINGLE_FILE -sEXPORTED_FUNCTIONS=_step,_palette,_selected,_setSample,_setSprite,_swatch,_initialSprite,_playScan,_scanWait,_advanceScan,_stopScan -sEXPORTED_RUNTIME_METHODS=HEAPU32,ccall --no-entry
.PHONY: web test-web test-browser
build/web/show.js: $(showroom_src) $(headers)
	@mkdir -p $(@D)
	$(EMXX) $(webflags) $< -o $@

build/web/oracle.js: $(showroom_src) $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p $(@D)
	$(EMXX) $(webflags) -DORACLE -Ireference/core $< -o $@

build/web/oracle-native: $(showroom_src) $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p $(@D)
	$(CXX) $(flags) -ffp-contract=off -DORACLE -Ireference/core $< -o $@

build/web/test-views.js: tests/core/views.cpp $(headers)
	@mkdir -p $(@D)
	$(EMXX) -std=c++17 -O2 -fno-exceptions -Iinclude -sSINGLE_FILE $< -o $@

test-web: verify build/web/test-views.js build/web/oracle-native build/web/show.js build/web/oracle.js tests/web/parity.cjs
	node build/web/test-views.js
	TZ=UTC node tests/web/parity.cjs

web: build/web/index.html
build/web/logo.path: tools/generators/logo.cpp $(headers)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o build/web/logo
	./build/web/logo > $@

build/web/index.html: build/web/show.js build/web/logo.path examples/showroom/web/index.html examples/showroom/web/symbols.json include/amber8/LICENSE
	python3 -c 'from pathlib import Path as P; P("$@").write_text(P("examples/showroom/web/index.html").read_text().replace("GLYPH_EIGHT", P("build/web/logo.path").read_text()).replace("/*CATALOG*/",P("examples/showroom/web/symbols.json").read_text()).replace("/*ENGINE*/",P("$<").read_text()).replace("<!--LICENSE-->", "<!--"+P("include/amber8/LICENSE").read_text()+"-->"))'

test-browser: web
	$(BROWSER_PYTHON) tests/web/browser.py
	@for bits in 1 2 3; do $(CXX) $(flags) -Ibuild/web -DEXPORT_BITS=$$bits tests/web/export.cpp -o build/web/test-export && ./build/web/test-export || exit 1; done
	@echo "Packed sprite exports verified at all three depths"

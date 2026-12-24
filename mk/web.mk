EMXX ?= em++
BROWSER_PYTHON ?= $(if $(wildcard build/toolchains/browser/bin/python),build/toolchains/browser/bin/python,python3)
webflags = -std=c++17 -O2 -Iinclude -sMODULARIZE -sEXPORT_NAME=Amber8 -sSINGLE_FILE -sEXPORTED_FUNCTIONS=_directoryKey,_directoryText,_directoryPoint,_directoryEditing,_webBounds,_webKey,_webPointer,_step,_palette,_selected,_setSample,_setReading,_setSprite,_swatch,_initialSprite,_playScan,_scanWait,_advanceScan,_stopScan -sEXPORTED_RUNTIME_METHODS=HEAPU32,ccall --no-entry
.PHONY: web test-web test-browser
build/web/show.js: $(showroom_src) examples/showroom/web/input.hpp $(headers) $(type_web)
	@mkdir -p $(@D)
	$(EMXX) $(webflags) $< -o $@ $(type_weblink)

build/web/oracle.js: $(showroom_src) examples/showroom/web/input.hpp $(headers) $(wildcard reference/core/*.hpp) $(type_web)
	@mkdir -p $(@D)
	$(EMXX) $(webflags) -DORACLE -Ireference/core $< -o $@ $(type_weblink)

build/web/oracle-native: $(showroom_src) $(headers) $(wildcard reference/core/*.hpp) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -ffp-contract=off -DORACLE -Ireference/core $< -o $@ $(type_link)

build/web/test-views.js: tests/core/views.cpp $(headers) $(type_web)
	@mkdir -p $(@D)
	$(EMXX) -std=c++17 -O2 -fno-exceptions -Iinclude -sSINGLE_FILE $< -o $@ $(type_weblink)

build/web/test-graphics.js: tests/core/graphics.cpp $(headers) $(type_web)
	@mkdir -p $(@D)
	$(EMXX) -std=c++17 -O2 -Iinclude -sSINGLE_FILE $< -o $@ $(type_weblink)

build/web/test-sprites.js: tests/core/sprites.cpp $(headers) $(wildcard tests/fixtures/sprites/*) $(type_web)
	@mkdir -p $(@D)
	$(EMXX) -std=c++17 -O2 -Iinclude -sSINGLE_FILE --embed-file tests/fixtures/sprites $< -o $@ $(type_weblink)

build/web/test-input.js: tests/core/input.cpp $(headers) $(type_web)
	@mkdir -p $(@D)
	$(EMXX) -std=c++17 -O2 -Iinclude -sSINGLE_FILE $< -o $@ $(type_weblink)

build/web/test-widgets.js: tests/core/widgets.cpp $(headers) $(type_web)
	@mkdir -p $(@D)
	$(EMXX) -std=c++17 -O2 -Iinclude -sSINGLE_FILE $< -o $@ $(type_weblink)

build/web/test-typography.js: tests/core/typography.cpp $(headers) $(type_web)
	@mkdir -p $(@D)
	$(EMXX) -std=c++17 -O2 -Iinclude -sSINGLE_FILE $< -o $@ $(type_weblink)

test-web: verify build/native/test-widgets build/web/test-widgets.js build/native/test-input build/web/test-input.js build/native/test-sprites build/web/test-sprites.js build/native/test-typography build/web/test-typography.js build/native/test-graphics build/web/test-graphics.js build/web/test-views.js build/web/oracle-native build/web/show.js build/web/oracle.js tests/web/parity.cjs
	./build/native/test-sprites > build/web/sprites-native.rgb
	node build/web/test-sprites.js > build/web/sprites-wasm.rgb
	cmp build/web/sprites-native.rgb build/web/sprites-wasm.rgb
	./build/native/test-input > build/web/input-native.txt
	node build/web/test-input.js > build/web/input-wasm.txt
	cmp build/web/input-native.txt build/web/input-wasm.txt
	./build/native/test-widgets > build/web/widgets-native.rgb
	node build/web/test-widgets.js > build/web/widgets-wasm.rgb
	cmp build/web/widgets-native.rgb build/web/widgets-wasm.rgb
	./build/native/test-typography > build/web/typography-native.rgb
	node build/web/test-typography.js > build/web/typography-wasm.rgb
	cmp build/web/typography-native.rgb build/web/typography-wasm.rgb
	./build/native/test-graphics > build/web/graphics-native.rgb
	node build/web/test-graphics.js > build/web/graphics-wasm.rgb
	cmp build/web/graphics-native.rgb build/web/graphics-wasm.rgb
	node build/web/test-views.js
	TZ=UTC node tests/web/parity.cjs

web: build/web/index.html
build/web/logo.path: tools/generators/logo.cpp $(headers)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o build/web/logo
	./build/web/logo > $@

build/web/index.html: build/web/show.js build/web/logo.path examples/showroom/web/index.html examples/showroom/web/symbols.json include/amber8/LICENSE $(wildcard fonts/*.txt) tools/web_showroom.py
	python3 tools/web_showroom.py $@ $< "$(type_src)" "$(TYPE_PORTS)" "$(TYPE_FT)" "$(TYPE_HB)"

test-browser: web $(type_native)
	$(BROWSER_PYTHON) tests/web/browser.py
	@for bits in 1 2 3; do $(CXX) $(flags) -Ibuild/web -DEXPORT_BITS=$$bits tests/web/export.cpp -o build/web/test-export $(type_link) && ./build/web/test-export || exit 1; done
	@echo "RGB sprite exports verified for all three quantization settings"

build/web/test-typeface.js: tests/core/typeface.cpp $(headers) $(type_web)
	@mkdir -p $(@D)
	$(EMXX) -std=c++17 -O2 -Iinclude -sSINGLE_FILE $< -o $@ $(type_weblink)
.PHONY: test-web-typeface
test-web: test-web-typeface
test-web-typeface: build/web/test-typeface.js build/native/test-typeface
	./build/native/test-typeface > build/web/typeface-native.rgb
	node build/web/test-typeface.js > build/web/typeface-wasm.rgb
	cmp build/web/typeface-native.rgb build/web/typeface-wasm.rgb

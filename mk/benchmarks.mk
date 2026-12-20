benchmark: build/benchmarks/widgets verify build/native/run build/benchmarks/amber8 build/benchmarks/phosphor
	@./build/benchmarks/widgets > build/benchmarks/widgets.json
	@echo Receiver && cat build/benchmarks/widgets.json
	@./build/benchmarks/amber8 > build/benchmarks/amber8.json
	@./build/benchmarks/phosphor > build/benchmarks/phosphor.json
	@echo Amber8 && cat build/benchmarks/amber8.json
	@echo Phosphor && cat build/benchmarks/phosphor.json
	@./build/native/run benchmark > build/benchmarks/results.json
	@cat build/benchmarks/results.json

build/benchmarks/amber8 build/benchmarks/phosphor: benchmarks/text.cpp $(radio_headers) $(headers) reference/core/lake.hpp
	@mkdir -p $(@D)
	$(CXX) $(flags) $(if $(filter build/benchmarks/phosphor,$@),-DPHOSPHOR -Ireference/core) $< -o $@

build/benchmarks/widgets: benchmarks/text.cpp $(radio_headers) $(headers)
	@mkdir -p $(@D)
	$(CXX) $(flags) -DRECEIVER $< -o $@

benchmark-sdl: sdl3
	@mkdir -p build/benchmarks
	@./build/native/showroom --benchmark > build/benchmarks/sdl.json
	@cat build/benchmarks/sdl.json

compare = benchmarks/compare
compare_src = $(compare)/run.cpp $(compare)/scene.hpp $(compare)/renderer.hpp $(headers)
compare_flags = -O2 -std=c++17 -Iinclude -pthread $(if $(filter Darwin,$(shell uname)),-Wl$(comma)-dead_strip,-Wl$(comma)--gc-sections)
comma := ,
build/benchmarks/lv.a: $(compare)/lvgl.sh
	@mkdir -p $(@D)
	sh $<
build/benchmarks/cmp-amber build/benchmarks/cmp-spans: $(compare_src)
	@mkdir -p $(@D)
	$(CXX) $(compare_flags) $(if $(filter build/benchmarks/cmp-amber,$@),-DNATIVE_TEXT) $< -o $@
build/benchmarks/cmp-sdl: $(compare_src)
	@mkdir -p $(@D)
	$(CXX) $(compare_flags) -DRAW_SDL $(SDL_CFLAGS) $< -o $@ $(SDL_LIBS)
build/benchmarks/cmp-lvgl: $(compare_src) build/benchmarks/lv.a
	$(CXX) $(compare_flags) -DLV_SW -DLV_CONF_SKIP -DLV_COLOR_DEPTH=32 -Ibuild/benchmarks/lvgl-9.2.2 $< build/benchmarks/lv.a -o $@

ENGINES ?= amber spans sdl lvgl
.PHONY: benchmark-compare benchmark-pi report
benchmark-compare: $(addprefix build/benchmarks/cmp-,$(ENGINES))
	python3 $(compare)/measure.py $(ENGINES)
report:
	python3 $(compare)/report.py
benchmark-pi:
	sh $(compare)/pi.sh

.PHONY: benchmark-rescue
benchmark-rescue: verify build/benchmarks/rescue-pair
	./build/benchmarks/rescue-pair build/benchmarks/rescue.ppm > build/benchmarks/rescue-pair.jsonl
	@cat build/benchmarks/rescue-pair.jsonl

build/benchmarks/rescue-pair: benchmarks/rescue.cpp $(rescue_headers) $(headers) $(wildcard reference/core/*.hpp)
	@mkdir -p $(@D)
	$(CXX) $(flags) -ffp-contract=off -Ireference/core $< -o $@

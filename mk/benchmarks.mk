benchmark: build/benchmarks/widgets verify build/native/run build/benchmarks/amber8 build/benchmarks/phosphor
	@./build/benchmarks/widgets > build/benchmarks/widgets.json
	@echo Receiver && cat build/benchmarks/widgets.json
	@./build/benchmarks/amber8 > build/benchmarks/amber8.json
	@./build/benchmarks/phosphor > build/benchmarks/phosphor.json
	@echo Amber8 && cat build/benchmarks/amber8.json
	@echo Phosphor && cat build/benchmarks/phosphor.json
	@./build/native/run benchmark > build/benchmarks/results.json
	@cat build/benchmarks/results.json

build/benchmarks/amber8 build/benchmarks/phosphor: benchmarks/text.cpp $(radio_headers) $(headers) reference/core/lake.hpp $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $(if $(filter build/benchmarks/phosphor,$@),-DPHOSPHOR -Ireference/core) $< -o $@ $(if $(filter build/benchmarks/amber8,$@),$(type_link))

build/benchmarks/widgets: benchmarks/text.cpp $(radio_headers) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -DRECEIVER $< -o $@ $(type_link)

benchmark-sdl: sdl3
	@mkdir -p build/benchmarks
	@./build/native/showroom --benchmark > build/benchmarks/sdl.json
	@cat build/benchmarks/sdl.json

compare = benchmarks/compare
compare_src = $(compare)/run.cpp examples/radio/styles.hpp $(compare)/scene.hpp $(compare)/renderer.hpp $(headers)
compare_flags = -O2 -std=c++17 -Iinclude -pthread $(if $(filter Darwin,$(shell uname)),-Wl$(comma)-dead_strip,-Wl$(comma)--gc-sections)
comma := ,
build/benchmarks/lv.a: $(compare)/lvgl.sh
	@mkdir -p $(@D)
	sh $<
build/benchmarks/cmp-amber build/benchmarks/cmp-spans: $(compare_src) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(compare_flags) $(if $(filter build/benchmarks/cmp-amber,$@),-DNATIVE_TEXT) $< -o $@ $(type_link)
build/benchmarks/cmp-sdl: $(compare_src) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(compare_flags) -DRAW_SDL $(SDL_CFLAGS) $< -o $@ $(type_link)
build/benchmarks/cmp-lvgl: $(compare_src) build/benchmarks/lv.a $(type_native)
	$(CXX) $(compare_flags) -DLV_SW -DLV_CONF_SKIP -DLV_COLOR_DEPTH=32 -Ibuild/benchmarks/lvgl-9.2.2 $< build/benchmarks/lv.a -o $@ $(type_link)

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

build/benchmarks/rescue-pair: benchmarks/rescue.cpp $(rescue_headers) $(headers) $(wildcard reference/core/*.hpp) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -ffp-contract=off -Ireference/core $< -o $@ $(type_link)

.PHONY: benchmark-effects
benchmark-effects: build/benchmarks/effects
	@./build/benchmarks/effects > build/benchmarks/effects.jsonl
	@cat build/benchmarks/effects.jsonl

build/benchmarks/effects: benchmarks/effects.cpp $(radio_headers) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

# Standard headless workloads. Keep the short reference benchmark independent.
standard_src = benchmarks/standard/main.cpp examples/radio/styles.hpp $(art_headers) $(compare)/scene.hpp $(compare)/renderer.hpp \
               examples/showroom/spectrum.hpp examples/pixelart/art.hpp $(rescue_headers) $(headers)
standard_flags = -DNATIVE_TEXT -ffp-contract=off
build/benchmarks/standard/suite: $(standard_src) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $(standard_flags) $< -o $@ $(type_link)

build/benchmarks/standard/zero.o: $(standard_src) build/toolchains/pi-sysroot/.ready
	@mkdir -p $(@D)
	$(PI_CXX) $(pi_flags) $(standard_flags) -c $< -o $@

build/benchmarks/standard/hdmi.o: $(standard_src) benchmarks/standard/output.hpp $(wildcard backends/sdl3/*.hpp) build/toolchains/pi-sysroot/.ready
	@mkdir -p $(@D)
	$(PI_CXX) $(pi_flags) $(standard_flags) -DSTANDARD_DISPLAY -c $< -o $@

build/benchmarks/standard/hdmi: build/benchmarks/standard/hdmi.o
build/benchmarks/standard/zero: build/benchmarks/standard/zero.o
build/benchmarks/standard/hdmi build/benchmarks/standard/zero: build/pi/type.a
	$(PI_LLD) -flavor gnu -m armelf_linux_eabi -pie -z relro -z now \
		--dynamic-linker /lib/ld-linux-armhf.so.3 $(pi_lib)/Scrt1.o $(pi_lib)/crti.o $(pi_gcc)/crtbeginS.o \
		$^ -L$(pi_lib) -L$(pi_root)/lib/$(pi_arch) -l:libSDL3.so.0 -l:libstdc++.so.6 \
		-l:libm.so.6 -l:libgcc_s.so.1 -l:libc.so.6 $(pi_gcc)/libgcc.a \
		$(pi_gcc)/crtendS.o $(pi_lib)/crtn.o -o $@

.PHONY: benchmark-standard benchmark-standard-zero
benchmark-standard: build/benchmarks/standard/suite
	python3 benchmarks/standard/run.py $< "$(CXX)"
benchmark-standard-zero: build/benchmarks/standard/zero
	python3 benchmarks/standard/run.py $< "$(PI_CXX)" "$(call remote_host,PI_HOST)" "$(PI_KEY)"

.PHONY: test-standard
test-standard: build/benchmarks/standard/suite
	python3 -B benchmarks/standard/test.py $<

.PHONY: benchmark-display-zero benchmark-pair-zero
benchmark-display-zero: build/benchmarks/standard/hdmi
	python3 benchmarks/standard/run.py $< "$(PI_CXX)" "$(call remote_host,PI_HOST)" "$(PI_KEY)" display
benchmark-pair-zero: build/benchmarks/standard/zero build/benchmarks/standard/hdmi
	python3 benchmarks/standard/run.py $< "$(PI_CXX)" "$(call remote_host,PI_HOST)" "$(PI_KEY)" quiet
	python3 benchmarks/standard/run.py build/benchmarks/standard/hdmi "$(PI_CXX)" "$(call remote_host,PI_HOST)" "$(PI_KEY)" display
	python3 -B benchmarks/standard/compare.py

.PHONY: test-standard-display
build/benchmarks/standard/check-display: $(standard_src) benchmarks/standard/output.hpp $(wildcard backends/sdl3/*.hpp) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $(standard_flags) -DSTANDARD_DISPLAY -Ibackends $(SDL_CFLAGS) $< -o $@ $(type_link)
test-standard-display: build/benchmarks/standard/suite build/benchmarks/standard/check-display
	SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software python3 -B benchmarks/standard/test.py $^

.PHONY: benchmark-blit
benchmark-blit: build/benchmarks/blit
	./build/benchmarks/blit

build/benchmarks/blit: benchmarks/blit.cpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

.PHONY: benchmark-blend
benchmark-blend: build/benchmarks/blend
	./$< > build/benchmarks/blend.csv
	./$< canvas > build/benchmarks/blend-canvas.csv
	python3 -B benchmarks/blend.py build/benchmarks/blend.csv build/benchmarks/blend-canvas.csv

build/benchmarks/blend: benchmarks/blend.cpp $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) $< -o $@ $(type_link)

.PHONY: test-renderer
test-renderer: build/benchmarks/renderer
	SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software ./$< software 0

build/benchmarks/renderer: benchmarks/renderer.cpp $(wildcard backends/sdl3/*.hpp) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -Ibackends $(SDL_CFLAGS) $< -o $@ $(type_link)

.PHONY: benchmark-uploads
benchmark-uploads: build/benchmarks/uploads
	@set -e; for t in 1 2 3; do SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software $< $$t; done > build/benchmarks/uploads.raw
	python3 -B benchmarks/uploads.py build/benchmarks/uploads.raw

build/benchmarks/uploads: benchmarks/uploads.cpp backends/amber8/sdl3.hpp $(wildcard backends/sdl3/*.hpp) $(headers) $(type_native)
	@mkdir -p $(@D)
	$(CXX) $(flags) -Ibackends $(SDL_CFLAGS) $< -o $@ $(type_link)

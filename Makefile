CXXFLAGS ?= -O2
.PHONY: test benchmark verify
verify:
	@sha256sum --quiet -c reference/SHA256SUMS

build/run: main.cpp $(wildcard reference/core/*.hpp) reference/REVISION Makefile
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -std=c++17 -Ireference/core main.cpp -o $@

test: build/menu build/receiver verify build/run build/frame build/core
	@./build/core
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

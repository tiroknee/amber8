CXXFLAGS ?= -O2
.PHONY: test benchmark verify
verify:
	@sha256sum --quiet -c reference/SHA256SUMS

build/run: main.cpp $(wildcard reference/core/*.hpp) reference/REVISION Makefile
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -std=c++17 -Ireference/core main.cpp -o $@

test: verify build/run
	@./build/run test
	@for scene in text menu redraw; do cmp baseline/$$scene.ppm build/$$scene.ppm || exit 1; done
	@echo "Frames and idle checks passed"

benchmark: verify build/run
	@./build/run benchmark > build/results.json
	@cat build/results.json

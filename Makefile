CXXFLAGS ?= -O2
.PHONY: test benchmark verify
verify:
	@sha256sum --quiet -c reference/SHA256SUMS

headers = $(wildcard include/amber8/*.hpp) Makefile $(wildcard mk/*.mk)
flags = $(CXXFLAGS) -std=c++17 -Iinclude

rescue_headers = $(wildcard examples/rescue/*.hpp) examples/rescue/REVISION examples/rescue/LICENSE

art_headers = examples/pixelart/packed.hpp examples/pixelart/pixel_editor.hpp
radio_headers = examples/radio/styles.hpp examples/radio/rnet.hpp examples/radio/receiver.hpp
showroom_src = examples/showroom/show.cpp $(art_headers) examples/showroom/show.hpp examples/showroom/directory.hpp examples/showroom/spectrum.hpp examples/showroom/reading.hpp examples/showroom/reading/glyphs.hpp examples/showroom/reading/terminal_glyphs.hpp \
               examples/pixelart/comparison.hpp examples/pixelart/art.hpp $(radio_headers)

include mk/typography.mk
include mk/native.mk
include mk/web.mk
include mk/benchmarks.mk
include mk/pi.mk
include mk/arm64.mk

# Keep local toolchains, downloaded archives and experiment logs across rebuilds.
.PHONY: clean
clean:
	@test ! -L build || { echo "Refusing to clean a symlinked build directory" >&2; exit 1; }
	@test ! -e build/pi/sysroot || { echo "Move the legacy build/pi/sysroot to build/toolchains/pi-sysroot before cleaning" >&2; exit 1; }
	rm -rf build/native build/web build/benchmarks build/pi build/arm64

.PHONY: package test-package
package: $(type_assets)
	python3 tools/package.py
test-package: package $(type_native)
	python3 tools/package.py --test "$(CXX)" "$(package_includes)" "$(package_deps)"
.PHONY: test-package-stage
test-package-stage: $(type_native)
	python3 tools/package.py --test-stage "$(CXX)" "$(package_includes)" "$(package_deps)"

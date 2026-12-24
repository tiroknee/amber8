# Keep generator dependencies, derived assets and third-party objects local.
type_dir = build/typography
type_src = $(type_dir)/SDL_ttf-release-3.2.2
type_archive = $(type_dir)/SDL_ttf-3.2.2.tar.gz
type_assets = $(type_dir)/faces.inc
type_headers = $(wildcard include/amber8/*.hpp)
type_c = SDL_ttf SDL_hashtable SDL_hashtable_ttf SDL_surface_textengine SDL_renderer_textengine SDL_gpu_textengine
type_native = $(type_dir)/native/libamber8.a
type_web = $(type_dir)/web/libamber8.a
type_cppflags = -Iinclude -iquote $(type_dir) -std=c++17
type_source_header = $(type_src)/include/SDL3_ttf/SDL_ttf.h
type_system := $(shell pkg-config --exists 'sdl3-ttf >= 3.2.2' 2>/dev/null && echo yes)
ifeq ($(type_system),yes)
type_includes = $(shell pkg-config --cflags sdl3-ttf)
type_deps = $(shell pkg-config --libs sdl3-ttf) $(SDL_LIBS)
else
type_objects = $(addprefix $(type_dir)/native/,$(addsuffix .o,$(type_c)))
type_includes = -I$(type_src)/include $(SDL_CFLAGS)
ifeq ($(shell uname),Darwin)
brew_prefix := $(shell brew --prefix)
type_ft_flags = -I$(brew_prefix)/include/freetype2 -I$(brew_prefix)/include/harfbuzz
type_deps = $(SDL_LIBS) -L$(brew_prefix)/lib -lfreetype -lharfbuzz
else
type_ft_flags = $(shell pkg-config --cflags freetype2 harfbuzz)
type_deps = $(SDL_LIBS) $(shell pkg-config --libs freetype2 harfbuzz)
endif
$(type_dir)/native/typography.o: $(type_source_header)
endif
package_includes = $(SDL_CFLAGS) $(if $(type_system),$(type_includes),-I$(abspath $(type_src)/include))
package_deps = $(abspath $(type_objects)) $(type_deps)
type_link = $(type_native) $(type_deps)
type_ports = --use-port=sdl3 --use-port=freetype --use-port=harfbuzz
type_weblink = $(type_web) $(type_ports) -flto -sALLOW_MEMORY_GROWTH

$(type_archive):
	@mkdir -p $(@D)
	curl -fLsS https://codeload.github.com/libsdl-org/SDL_ttf/tar.gz/refs/tags/release-3.2.2 -o $@.tmp
	mv $@.tmp $@

$(type_source_header): $(type_archive)
	@echo 'ff6b81d3dc39d843cc3ead6dedd68043a79513d266792ea89445547ef4e9b073  $<' | sha256sum -c -
	tar xzf $< -C $(type_dir)
	@touch $@

$(type_dir)/python/fontTools/__init__.py:
	python3 -m pip install --target $(type_dir)/python --no-cache-dir fonttools==4.69.1

$(type_dir)/cells.txt: tools/generators/cells.cpp include/amber8/font.hpp include/amber8/symbols.hpp examples/showroom/reading/terminal_glyphs.hpp
	@mkdir -p $(@D)
	$(CXX) -Iinclude -std=c++17 $< -o $(type_dir)/cells
	$(type_dir)/cells > $@
$(type_assets): tools/generators/typefaces.py $(type_dir)/cells.txt $(wildcard fonts/*.ttf) $(type_dir)/python/fontTools/__init__.py
	PYTHONPATH=$(type_dir)/python python3 $< $(type_dir) $(type_dir)/cells.txt

$(type_dir)/native/%.o: $(type_source_header) mk/typography.mk
	@mkdir -p $(@D)
	$(CC) -O2 $(type_includes) $(type_ft_flags) -DTTF_USE_HARFBUZZ=1 -c $(type_src)/src/$*.c -o $@
$(type_dir)/native/typography.o: src/typography.cpp $(type_headers) $(type_assets) mk/typography.mk
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(type_cppflags) $(type_includes) -c src/typography.cpp -o $@
$(type_native): $(type_dir)/native/typography.o $(type_objects)
	$(AR) rcs $@.tmp $^
	mv $@.tmp $@

EMCC ?= emcc
EMAR ?= emar
$(type_dir)/web/%.o: $(type_source_header) mk/typography.mk
	@mkdir -p $(@D)
	$(EMCC) -O2 -flto -I$(type_src)/include $(type_ports) -DTTF_USE_HARFBUZZ=1 -c $(type_src)/src/$*.c -o $@
$(type_dir)/web/typography.o: src/typography.cpp $(type_headers) $(type_assets) $(type_source_header) mk/typography.mk
	@mkdir -p $(@D)
	$(EMXX) -O2 -flto -fno-exceptions $(type_cppflags) -I$(type_src)/include $(type_ports) -c $< -o $@
$(type_web): $(type_dir)/web/typography.o $(addprefix $(type_dir)/web/,$(addsuffix .o,$(type_c)))
	$(EMAR) rcs $@ $^

.PHONY: typography print-type-libs
typography: $(type_native)
print-type-libs:
	@echo $(type_link)

# Pi sysroots only need their normal SDL3. Cross-compile font dependencies
# statically from the same sources used for WebAssembly.
TYPE_PORTS ?= build/toolchains/emsdk/upstream/emscripten/cache/ports
TYPE_FT ?= $(TYPE_PORTS)/freetype/freetype-VER-2-13-3
TYPE_HB ?= $(TYPE_PORTS)/harfbuzz/harfbuzz-3.2.0
.PHONY: type-ports
type-ports:
	@mkdir -p $(type_dir)
	@printf "int amber8_ports;\n" | $(EMCC) --use-port=freetype --use-port=harfbuzz -flto -c -x c - -o $(type_dir)/ports.o
build/arm64/type.a: type_flags = $(arm64_flags)
build/pi/type.a: type_flags = $(pi_flags)
build/arm64/type.a: build/toolchains/arm64-sysroot/.ready
build/pi/type.a: build/toolchains/pi-sysroot/.ready
build/arm64/type.a build/pi/type.a: tools/pi/type-runtime.py src/typography.cpp $(type_assets) $(type_source_header) $(type_headers) mk/typography.mk
	python3 tools/pi/type-runtime.py $@ "$(PI_CXX)" "$(type_flags)" "$(type_src)" "$(TYPE_FT)" "$(TYPE_HB)"

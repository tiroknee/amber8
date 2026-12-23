# 64-bit Debian Linux. Separate from the ARMv6 Zero W snapshot and objects.
ARM64_KEY ?=
ARM64_SDL_PREFIX ?=
arm64_root = build/toolchains/arm64-sysroot
arm64_arch = aarch64-linux-gnu
arm64_inc = $(arm64_root)/usr/include
arm64_lib = $(arm64_root)/usr/lib/$(arm64_arch)
arm64_gcc = $(firstword $(wildcard $(arm64_root)/usr/lib/gcc/$(arm64_arch)/*))
arm64_obj = build/arm64/native.o build/arm64/show.o build/arm64/host.o
arm64_flags = --target=$(arm64_arch) --sysroot=$(arm64_root) -nostdinc++ \
    -isystem $(arm64_inc)/c++/$(notdir $(arm64_gcc)) \
    -isystem $(arm64_inc)/$(arm64_arch)/c++/$(notdir $(arm64_gcc)) \
    -isystem $(arm64_inc)/$(arm64_arch) -isystem $(arm64_inc) \
    -isystem $(arm64_root)/include -Iinclude -Ibackends -D_REENTRANT -std=c++17 -O2 -fPIE -MMD -MP

.PHONY: arm64-setup arm64 test-arm64 benchmark-standard-arm64
arm64-setup:
	python3 tools/pi/pi.py setup-arm64 "$(call remote_host,ARM64_HOST)" "$(ARM64_KEY)" "$(ARM64_SDL_PREFIX)"

$(arm64_root)/.ready:
	@echo 'Run make arm64-setup with the ARM64 Pi connected first.' >&2; exit 1

build/arm64/native.o: examples/showroom/native/main.cpp
build/arm64/show.o: examples/showroom/show.cpp
build/arm64/host.o: examples/rescue/host.cpp
build/arm64/suite.o: benchmarks/standard/main.cpp
build/arm64/suite.o: arm64_extra = $(standard_flags)
$(arm64_obj) build/arm64/suite.o: $(arm64_root)/.ready Makefile mk/arm64.mk
	@mkdir -p $(@D)
	$(PI_CXX) $(arm64_flags) $(arm64_extra) -c $(filter %.cpp,$^) -o $@
-include $(arm64_obj:.o=.d) build/arm64/suite.d

build/arm64/showroom: $(arm64_obj)
build/arm64/suite: build/arm64/suite.o
build/arm64/showroom build/arm64/suite:
	$(PI_LLD) -flavor gnu -m aarch64linux -pie -z relro -z now \
		--dynamic-linker /lib/ld-linux-aarch64.so.1 $(arm64_lib)/Scrt1.o $(arm64_lib)/crti.o $(arm64_gcc)/crtbeginS.o \
		$^ -L$(arm64_lib) $(if $(filter %/showroom,$@),-L$(arm64_root)/lib/$(arm64_arch) -l:libSDL3.so.0) \
		-l:libstdc++.so.6 -l:libm.so.6 -l:libgcc_s.so.1 -l:libc.so.6 $(arm64_gcc)/libgcc.a \
		$(arm64_gcc)/crtendS.o $(arm64_lib)/crtn.o -o $@

arm64: build/arm64/showroom build/arm64/suite
test-arm64: build/arm64/showroom
	python3 tools/pi/pi.py test-arm64 "$(call remote_host,ARM64_HOST)" "$(ARM64_KEY)"
benchmark-standard-arm64: build/arm64/suite
	python3 benchmarks/standard/run.py $< "$(PI_CXX)" "$(call remote_host,ARM64_HOST)" "$(ARM64_KEY)"

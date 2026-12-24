# Original Raspberry Pi Zero W (32-bit Raspberry Pi OS).
PI_KEY ?=
# Resolve only in remote recipes. An empty host selects local execution in the benchmark runner.
remote_host = $(if $(strip $($(1))),$(strip $($(1))),$(error Set $(1) to a trusted SSH destination))
PI_CXX ?= clang++
PI_LLD ?= $(if $(wildcard build/toolchains/emsdk/upstream/bin/lld),build/toolchains/emsdk/upstream/bin/lld,lld)
pi_root = build/toolchains/pi-sysroot
pi_inc = $(pi_root)/usr/include
pi_arch = arm-linux-gnueabihf
pi_lib = $(pi_root)/usr/lib/$(pi_arch)
pi_gcc = $(firstword $(wildcard $(pi_root)/usr/lib/gcc/$(pi_arch)/*))
pi_obj = build/pi/native.o build/pi/show.o build/pi/host.o
pi_flags = --target=$(pi_arch) -mcpu=arm1176jzf-s -mfpu=vfp -mfloat-abi=hard -marm \
	--sysroot=$(pi_root) -nostdinc++ -isystem $(pi_inc)/c++/$(notdir $(pi_gcc)) \
	-isystem $(pi_inc)/$(pi_arch)/c++/$(notdir $(pi_gcc)) -isystem $(pi_inc)/$(pi_arch) \
	-isystem $(pi_inc) -Iinclude -Ibackends -D_REENTRANT -std=c++17 -O2 -fPIE -MMD -MP
.PHONY: pi-setup pi test-pi deploy-pi
pi-setup:
	python3 tools/pi/pi.py setup "$(call remote_host,PI_HOST)" "$(PI_KEY)"

$(pi_root)/.ready:
	@echo 'Run make pi-setup with the Zero W connected first.' >&2; exit 1

build/pi/host.o: examples/rescue/host.cpp
build/pi/native.o: examples/showroom/native/main.cpp
build/pi/show.o: examples/showroom/show.cpp
$(pi_obj): $(pi_root)/.ready Makefile mk/pi.mk
	@mkdir -p $(@D)
	$(PI_CXX) $(pi_flags) -c $(filter %.cpp,$^) -o $@
-include $(pi_obj:.o=.d)

build/pi/showroom: $(pi_obj) build/pi/type.a
	$(PI_LLD) -flavor gnu -m armelf_linux_eabi -pie -z relro -z now \
		--dynamic-linker /lib/ld-linux-armhf.so.3 $(pi_lib)/Scrt1.o $(pi_lib)/crti.o $(pi_gcc)/crtbeginS.o \
		$^ -L$(pi_lib) -L$(pi_root)/lib/$(pi_arch) -l:libSDL3.so.0 -l:libstdc++.so.6 \
		-l:libm.so.6 -l:libgcc_s.so.1 -l:libc.so.6 $(pi_gcc)/libgcc.a \
		$(pi_gcc)/crtendS.o $(pi_lib)/crtn.o -o $@
pi: build/pi/showroom
test-pi: pi
	python3 tools/pi/pi.py test
deploy-pi: test-pi
	python3 tools/pi/pi.py deploy "$(call remote_host,PI_HOST)" "$(PI_KEY)"

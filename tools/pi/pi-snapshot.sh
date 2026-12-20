#!/bin/sh
# Remote, read-only. Collect only build inputs and the minimal QEMU runtime.
set -eu
cd /
test "$(uname -m)" = armv6l
test "$(dpkg --print-architecture)" = armhf
lib=usr/lib/arm-linux-gnueabihf
gcc=usr/lib/gcc/arm-linux-gnueabihf/$(g++ -dumpversion)
deps=$(ldd /usr/bin/busybox "$lib/libSDL3.so.0" "$lib/libstdc++.so.6")
echo "$deps" | grep 'not found' >&2 && exit 1
runtime=$(echo "$deps" | awk '$2=="=>" && $1 !~ /armmem/ && $3 ~ /^(\/usr)?\/lib\// {print substr($3,2)}' | sort -u)
tar -chf - boot/firmware/kernel.img boot/firmware/bcm2708-rpi-zero-w.dtb \
    usr/bin/busybox lib/ld-linux-armhf.so.3 $runtime \
    "$lib"/libSDL3.so.0 "$lib"/libstdc++.so.6 "$lib"/crt[in]*.o "$lib"/Scrt1.o \
    "$gcc"/crtbeginS.o "$gcc"/crtendS.o "$gcc"/libgcc.a \
    usr/include/*.h usr/include/arm-linux-gnueabihf usr/include/c++/"$(g++ -dumpversion)" \
    usr/include/linux usr/include/asm-generic usr/include/SDL3

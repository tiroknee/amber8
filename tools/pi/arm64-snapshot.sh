#!/bin/sh
# Read-only Debian ARM64 compiler inputs. Follow the UAPI header symlinks.
set -eu
if [ "$(dpkg --print-architecture)" != arm64 ] || [ "$(g++ -dumpmachine)" != aarch64-linux-gnu ]; then
    echo "Expected a Debian ARM64 userland with native g++" >&2
    exit 1
fi
case "$1" in /*) ;; *) echo "Use an absolute SDL3 prefix" >&2; exit 1 ;; esac
cd /
arch=aarch64-linux-gnu
lib=usr/lib/$arch
version=$(g++ -dumpversion)
gcc=usr/lib/gcc/$arch/$version
tar -chf - "$lib"/Scrt1.o "$lib"/crti.o "$lib"/crtn.o \
    "$lib"/libstdc++.so.6 "$lib"/libm.so.6 "$lib"/libgcc_s.so.1 "$lib"/libc.so.6 \
    "$gcc"/crtbeginS.o "$gcc"/crtendS.o "$gcc"/libgcc.a \
    usr/include/*.h usr/include/$arch usr/include/c++/"$version" \
    usr/include/linux usr/include/asm-generic \
    -C "$1" include/SDL3 lib/$arch/libSDL3.so.0

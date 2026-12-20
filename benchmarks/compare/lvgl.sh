#!/bin/sh
set -eu
mkdir -p build/dependencies build/benchmarks
cd build/dependencies
v=9.2.2
if [ ! -f lvgl.tgz ]; then
    curl -fsSL "https://codeload.github.com/lvgl/lvgl/tar.gz/refs/tags/v$v" -o lvgl.tmp
    mv lvgl.tmp lvgl.tgz
fi
python3 -c 'import hashlib,sys; sys.exit(hashlib.sha256(open("lvgl.tgz","rb").read()).hexdigest() != "129b4e00e06639fa79d7e8a6cab3c1ecce2445b1a246652ccd34f22e7b17ad6f")'
cd ../benchmarks
tar xzf ../dependencies/lvgl.tgz "lvgl-$v/src" "lvgl-$v/lvgl.h" "lvgl-$v/lv_version.h" "lvgl-$v/LICENCE.txt"
mkdir -p obj
cd obj
find "../lvgl-$v/src" -name '*.c' | xargs -P "${JOBS:-2}" -n 12 cc -O2 -ffunction-sections -fdata-sections -DLV_CONF_SKIP -DLV_COLOR_DEPTH=32 -c
ar rcs ../lv.a ./*.o

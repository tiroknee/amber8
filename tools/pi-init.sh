#!/busybox sh
set -e
/busybox mount -t devtmpfs devtmpfs /dev
exec </dev/console >/dev/console 2>&1
/busybox mount -t proc proc /proc
/busybox mount -t sysfs sysfs /sys
/busybox uname -a
test "$(/busybox uname -m)" = armv6l
export SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software HOME=/tmp
/showroom --test
/showroom --rescue-check --partial --cpu-budget 50
echo AMBER8-ZERO-PASS
exec /busybox sleep 300

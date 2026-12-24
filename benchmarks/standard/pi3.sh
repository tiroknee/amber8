# Run in a private temporary directory. The only stdin data is the executable.
set -eu
test "$(uname -m)" = aarch64
model=$(tr -d '\000' </proc/device-tree/model)
test "$model" = 'Raspberry Pi 3 Model B Rev 1.2'
grep -qx connected /sys/class/drm/*HDMI*/status
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
cd "$dir"
cat > suite
echo "$1  suite" | sha256sum -c --quiet
chmod 700 suite
lib="$2/lib/aarch64-linux-gnu"
export LD_LIBRARY_PATH="$lib:$lib/pulseaudio"
# On Lite, use a temporary graphics runtime, leaving system packages alone.
if [ ! -f /usr/lib/aarch64-linux-gnu/dri/vc4_dri.so ]; then
    apt-get download libegl1 libegl-mesa0 libgl1-mesa-dri libgles2 libgl1 libglx-mesa0 \
        libglx0 libglvnd0 libxcb-glx0 libxxf86vm1 libvulkan1 mesa-libgallium libgbm1 \
        libx11-xcb1 libxcb-present0 libxcb-sync1 libxshmfence1 libxcb-shm0 >&2
    for f in *.deb; do dpkg-deb -x "$f" root; done
    g="$dir/root/usr/lib/aarch64-linux-gnu"
    export LD_LIBRARY_PATH="$g:$LD_LIBRARY_PATH" LIBGL_DRIVERS_PATH="$g/dri" \
        GBM_BACKENDS_PATH="$g/gbm" __EGL_VENDOR_LIBRARY_DIRS="$dir/root/usr/share/glvnd/egl_vendor.d"
    mesa=$(dpkg-deb -f mesa-libgallium_*.deb Version)
else
    mesa=$(dpkg-query -W -f='${Version}' libgl1-mesa-dri)
fi
export SDL_VIDEO_DRIVER=kmsdrm SDL_RENDER_DRIVER=opengl
printf '%s\n' "$model" "$(uname -r)" "$mesa"
state() {
    grep -qx connected /sys/class/drm/*HDMI*/status
    cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor
    flags=$(vcgencmd get_throttled)
    echo "$flags"
    value=${flags#*=}
    if [ "$((value & 65535))" -ne 0 ]; then
        echo "Active flags $flags" >&2
        bad=1
    fi
    vcgencmd measure_temp
}
trial=1
retries=0
while [ "$trial" -le 3 ]; do
    bad=0
    state > before
    {
        for scene in terminal dashboard animation game overlay idle; do
            echo "Trial $trial  $scene" >&2
            if [ "$scene" = idle ]; then
                ./suite idle 0
            else
                ./suite "$scene" 0 --samples
            fi
            state
        done
    } > round
    if [ "$bad" -eq 0 ]; then
        if [ "$trial" = 1 ]; then cat before; fi
        cat round
        trial=$((trial + 1))
    else
        echo "Discarding round $trial due to active flags" >&2
        retries=$((retries + 1))
        if [ "$retries" -gt 2 ]; then exit 1; fi
        sleep 5
    fi
done

#!/bin/sh
# Run over SSH after deployment. Operate only on the active user showroom.
set -eu
unit=amber8-showroom.service
pid() { systemctl --user show "$unit" -p MainPID --value; }
test "$(uname -m)" = armv6l
systemctl --user is-active --quiet "$unit"
app=$(readlink -e "/proc/$(pid)/exe")
case "$app" in
    "$HOME"/amber8.*/build/showroom-rescue) ;;
    *) echo "Unexpected showroom path: $app" >&2; exit 1 ;;
esac
exec 9>"$app.deploy.lock"
flock -n 9
verify() {
    printf '%s  %s\n' "$1" "/proc/$(pid)/exe" | sha256sum -c -
}
verify "$1"
printf '%s  %s\n' "$1" "$app" | sha256sum -c -
out=$(mktemp -d "$HOME/amber8-review.XXXXXXXX")
echo "Evidence: $out"
cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor
vcgencmd measure_temp
vcgencmd get_throttled
export SDL_VIDEO_DRIVER=kmsdrm
run() {
    echo "Running $*"
    timeout 100 "$app" --fullscreen --input-wait --partial --cpu-budget 50 "$@"
}
trap 'systemctl --user start "$unit"' EXIT
trap 'exit 1' HUP INT TERM
systemctl --user stop "$unit"
run --tour "$out/screens"
for i in 1 2 3; do run --benchmark; done
run --adaptive-check
vcgencmd measure_temp
vcgencmd get_throttled
systemctl --user start "$unit"
trap - EXIT
sleep 4
systemctl --user is-active "$unit"
verify "$1"

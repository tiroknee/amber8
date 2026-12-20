# Executed over SSH with the executable on stdin. Requires the test showroom.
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
candidate=$(mktemp "$app.new.XXXXXXXX")
restore=0
stopped=0
cleanup() {
    rm -f "$candidate"
    if [ "$restore" = 1 ]; then
        echo "Restoring previous showroom" >&2
        mv -f "$app.previous" "$app"
        systemctl --user restart "$unit"
    elif [ "$stopped" = 1 ]; then
        systemctl --user start "$unit"
    fi
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
cat > "$candidate"
printf '%s  %s\n' "$1" "$candidate" | sha256sum -c -
chmod 755 "$candidate"
SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software "$candidate" --test
if ! cmp -s "$candidate" "$app"; then
    ln -f "$app" "$app.previous"
    restore=1
    mv -f "$candidate" "$app"
fi
if [ "$2" = flight ] || [ "$2" = compare ]; then
    stopped=1
    systemctl --user stop "$unit"
    flight() {
        SDL_VIDEO_DRIVER=kmsdrm timeout 90 "$app" --fullscreen --input-wait --partial --cpu-budget 50 --rescue-check "$@"
    }
    if [ "$2" = compare ]; then
        flight --game-cpu-budget 50
    fi
    flight
fi
systemctl --user restart "$unit"
sleep 4
systemctl --user is-active "$unit"
printf '%s  %s\n' "$1" "/proc/$(pid)/exe" | sha256sum -c -
restore=0
stopped=0
echo "Running $app ($1)"

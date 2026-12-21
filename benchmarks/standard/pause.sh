# Sourced inside the SSH session after the temporary executable is verified.
unit=amber8-showroom.service
pid() { systemctl --user show "$unit" -p MainPID --value; }
test "$(uname -m)" = armv6l
systemctl --user is-active --quiet "$unit"
app=$(readlink -e "/proc/$(pid)/exe")
case "$app" in
    "$HOME"/amber8.*/build/showroom-rescue) ;;
    *) echo "Unexpected showroom path" >&2; exit 1 ;;
esac
exec 9>"$app.deploy.lock"
flock -n 9
original=$(sha256sum "$app" | cut -d' ' -f1)
verify_service() {
    systemctl --user is-active --quiet "$unit"
    echo "$original  /proc/$(pid)/exe" | sha256sum -c --quiet
}
verify_service
restore() {
    systemctl --user start "$unit"
    sleep 4
    verify_service
    echo "Showroom restored and verified" >&2
}
trap 'rm -f "$exe"; restore' EXIT
trap 'exit 1' HUP INT TERM
systemctl --user stop "$unit"
export SDL_VIDEO_DRIVER=kmsdrm

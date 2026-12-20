#!/bin/sh
set -eu
: "${PI:?Set PI to a verified SSH alias or user@host}"
case "$PI" in -*|*[!a-zA-Z0-9_.@-]*) exit 2;; esac
remote() {
    ssh -o BatchMode=yes -o StrictHostKeyChecking=yes -o ConnectTimeout=10 "$PI" "$@"
}
probe=$(remote 'set -e
cat /proc/device-tree/model; echo
uname -smr; cat /etc/os-release; free -h; df -h "$HOME"
for tool in make c++ cc python3 strip tar; do command -v "$tool"; done
pkg-config --modversion sdl3 || echo "SDL3 unavailable"
ls -l /dev/dri || :
for f in /sys/class/drm/*/status /sys/class/drm/*/modes; do
    if test -r "$f"; then echo "$f"; cat "$f"; fi
done
command -v kmsprint >/dev/null && kmsprint || :
command -v vcgencmd >/dev/null && vcgencmd get_throttled || :
grep -aq "Raspberry Pi" /proc/device-tree/model') || { printf '%s\n' "$probe"; exit 1; }
printf '%s\n' "$probe"
if test "${PROBE_ONLY:-0}" = 1; then exit; fi
git diff --quiet HEAD -- || { echo "Commit tracked changes before deployment"; exit 1; }
revision=$(git rev-parse HEAD)
dir=$(remote 'umask 077; mktemp -d amber8.XXXXXXXX')
echo "$dir" | grep -Ex 'amber8\.[a-zA-Z0-9]{8}' >/dev/null
mkdir -p "build/logs/$dir"
printf '%s\n' "$probe" > "build/logs/$dir/probe.txt"
git archive "$revision" > "build/logs/$dir/source.tar"
remote "cd $dir && tar xf -" < "build/logs/$dir/source.tar"
duration=${DURATION:-30}
case "$duration" in ''|*[!0-9]*) exit 2;; esac
remote "cd $dir && export REVISION=$revision DURATION=$duration JOBS=1 && sh -s" <<'REMOTE'
set -eu
make test
make benchmark
engines="amber spans"
if pkg-config --atleast-version=3.2 sdl3; then
    make test-sdl
    engines="$engines sdl"
else
    echo "SKIP SDL3 development files unavailable"
fi
if command -v curl >/dev/null && make build/benchmarks/lv.a; then
    engines="$engines lvgl"
else
    echo "SKIP LVGL archive or build unavailable"
fi
make benchmark-compare ENGINES="$engines"
make report
REMOTE
remote "cd $dir/build/benchmarks && tar cf - compare *.json" > "build/logs/$dir/results.tar"
tar xf "build/logs/$dir/results.tar" -C "build/logs/$dir"
echo "Local results in build/logs/$dir/compare. Remote checkout retained in ~/$dir"

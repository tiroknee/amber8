"""Run the same process-isolated cases locally or on the original Zero W."""
import hashlib
import json
from pathlib import Path
import shlex
import subprocess
import sys

CASES = [("idle", 0)] + [(name, rate) for name in
        ("terminal", "dashboard", "animation", "game") for rate in (15, 30, 60, 0)]

PROBE = r"""
set -eu
uname -srm
if [ "$(uname)" = Darwin ]; then
    sysctl -n machdep.cpu.brand_string
elif [ -r /proc/device-tree/model ]; then
    tr -d '\000' </proc/device-tree/model; echo
else
    awk -F ': ' '/model name/ {print $2; exit}' /proc/cpuinfo
fi
state() {
    if command -v vcgencmd >/dev/null; then
        vcgencmd get_throttled
        vcgencmd measure_temp
        cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor
    else
        echo unavailable
    fi
}
state
echo BEGIN
"""


def validate(rows):
    if [(r["scene"], r["target"]) for r in rows] != CASES:
        raise ValueError("Incomplete benchmark matrix")
    for r in rows:
        n, rate = r["frames"], r["target"]
        if r["scene"] == "idle":
            valid = n == 0 and r["seconds"] >= 9.99
        elif rate:
            valid = (n > 0 and n + r["skipped"] == rate*10 and
                     0 <= r["late"] <= n and r["seconds"] >= 9.99)
        else:
            valid = n == 600 and r["last_tick"] == 600
        # Elapsed time and throughput are rounded separately to 6 and 3 decimals.
        # A microsecond matters when an uncapped sweep lasts only milliseconds.
        elapsed, fps = r["seconds"], r["fps"]
        tolerance = 0.0000005 * fps + 0.0005 * elapsed + 1e-9
        if (not valid or r["peak_kib"] <= 0 or elapsed <= 0 or
                abs(n - elapsed * fps) > tolerance):
            raise ValueError(r)


def validate_display(r):
    sync = r["target"] != 0 or r["scene"] == "idle"
    if (r["driver"] != "kmsdrm" or r["vsync"] != int(sync)
            or min(r["output"]) <= 0 or r["hz"] <= 0
            or not 0 <= r["upload_pct"] <= 100
            or bool(r["frames"]) != bool(r["upload_pct"])
            or min(r["upload_ms"], r["compose_ms"], r["present_ms"]) < 0):
        raise ValueError(f"Invalid display measurement: {r}")


def run(binary, compiler, host=None, key=None, mode="headless"):
    binary = Path(binary)
    payload = binary.read_bytes()
    digest = hashlib.sha256(payload).hexdigest()
    script = PROBE
    if host:
        script += """
exe=$(mktemp)
trap 'rm -f "$exe"' EXIT
cat > "$exe"
echo '%s  '"$exe" | sha256sum -c --quiet
chmod 700 "$exe"
""" % digest
    else:
        script += 'exe=' + shlex.quote(str(binary.resolve())) + '\n'
    if mode not in ("headless", "quiet", "display"):
        raise ValueError(mode)
    prefix = ""
    if mode != "headless":
        if not host:
            raise ValueError("Expected a remote Zero W")
        if mode == "display":
            script += 'grep -qsx connected /sys/class/drm/*HDMI*/status || { echo "Connect HDMI first" >&2; exit 1; }\n'
        script += Path(__file__).with_name("pause.sh").read_text()
        prefix = "timeout 120 "
    script += ''.join(f'{prefix}"$exe" {name} {rate}\n' for name, rate in CASES)
    script += 'state\n'
    command = (["ssh", "-o", "BatchMode=yes", "-o", "ConnectTimeout=10"] +
               (["-i", key] if key else []) + [host, script] if host else ["sh", "-c", script])
    rows, info = [], []
    with subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
        if host:
            proc.stdin.write(payload)
        proc.stdin.close()
        print("Scene      Target   FPS   CPU%   MiB  p95 ms  Late  Skip", flush=True)
        for raw in proc.stdout:
            line = raw.decode().strip()
            if not line.startswith("{"):
                info.append(line)
                continue
            r = json.loads(line)
            if not rows and mode == "display":
                print(r["driver"], r["renderer"], r["output"], r["hz"], "Hz", flush=True)
            rows.append(r)
            label = r['target'] or ('idle' if r['scene'] == 'idle' else 'max')
            print(f"{r['scene']:10} {label:>4} {r['fps']:7.2f} {r['cpu_pct']:6.2f}"
                  f" {r['peak_kib']/1024:5.2f} {r['p95_ms']:7.3f}"
                  f" {r['late']:5} {r['skipped']:5}", flush=True)
        if proc.wait():
            raise SystemExit("Benchmark failed")
    validate(rows)
    if mode == "display":
        for row in rows:
            validate_display(row)
    marker = info.index("BEGIN")
    result = dict(version=1, mode=mode, resolution=[640, 360], os=info[0], hardware=info[1],
                  before=info[2:marker], after=info[marker+1:],
                  compiler=subprocess.check_output(shlex.split(compiler)+["--version"],
                                                   text=True).splitlines()[0],
                  executable_bytes=len(payload), sha256=digest, cases=rows)
    output = binary.with_suffix(".quiet.json" if mode == "quiet" else ".json")
    output.write_text(json.dumps(result, indent=2) + "\n")
    print(info[1], len(payload), "bytes", output)


if __name__ == "__main__":
    run(*sys.argv[1:])

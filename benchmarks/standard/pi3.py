"""Capture a Pi 3 HDMI run and compare with reviewed release data, read-only."""
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import shlex
from statistics import median
import subprocess
import sys
import tempfile

from repeat import summarize
from run import validate_display

HERE = Path(__file__).parent
SCENES = ("terminal", "dashboard", "animation", "game", "overlay", "idle")
METRICS = ("fps", "cpu_pct", "peak_kib", "uploaded_pixels", "upload_pct",
           "upload_ms", "compose_ms", "present_ms", "mean_ms", "median_ms", "p95_ms", "p99_ms")


def parse(raw, binary, compiler, revision):
    model, kernel, mesa, *lines = raw.splitlines()
    if len(lines) != 3 + 4 * len(SCENES) * 3:
        raise ValueError("Incomplete HDMI trials")
    states = [lines[i:i+3] for i in range(0, len(lines), 4)]
    temps = [float(t.split("=")[1].split("'")[0]) for _, _, t in states]
    flags = sorted({s.split("=")[1] for _, s, _ in states})
    for index, (_, flag, _) in enumerate(states):
        if int(flag.split("=")[1], 16) & 0xffff:
            raise ValueError(f"Active Pi power or thermal flags at sample {index}: {flag}")
    results = {s: [] for s in SCENES}
    versions = set()
    for scene, line in zip(SCENES * 3, lines[3::4]):
        row = json.loads(line)
        validate_display(row)
        frames = 0 if scene == "idle" else 300
        if (row["renderer"] != "opengl" or row["output"] != [1280, 720] or row["hz"] != 60
                or row["scene"] != scene or row["target"] or row["frames"] != frames
                or row["last_tick"] != frames or row["peak_kib"] <= 0
                or row["seconds"] <= 0 or row["fps"] < 0 or row["cpu_pct"] < 0
                or abs(row["seconds"] * row["fps"] - frames) > .01
                or not 0 <= row["uploaded_pixels"] <= 640 * 360 * frames
                or abs(row["upload_pct"] - 100*row["uploaded_pixels"]/(640*360*max(frames, 1))) > .00051
                or (frames and not row["uploaded_pixels"])):
            raise ValueError(f"Unexpected HDMI output or replay for {scene}")
        if frames:
            row.update(summarize(row.pop("samples_ms")))
        elif row["seconds"] < 9.99:
            raise ValueError("Short idle trial")
        versions.add(row["sdl"])
        results[scene].append(row)
    if len(versions) != 1 or any(g != states[0][0] for g, _, _ in states):
        raise ValueError("Configuration changed during measurement")
    cases = {}
    for scene, rows in results.items():
        if len({r["hash"] for r in rows}) != 1:
            raise ValueError(f"Unstable pixels in {scene}")
        cases[scene] = {}
        if scene != "idle":
            cases[scene]["trial_means_ms"] = [r["mean_ms"] for r in rows]
        cases[scene].update(hash=rows[0]["hash"], frames=rows[0]["frames"], vsync=rows[0]["vsync"],
                            **{k: median(r[k] for r in rows) for k in METRICS if k in rows[0]})
    return dict(protocol="pi3-hdmi-v1", model=model, kernel=kernel, mesa=mesa, compiler=compiler,
                sdl=versions.pop(), governor=states[0][0], output=[1280, 720], hz=60,
                renderer="opengl", driver="kmsdrm", revision=revision, temperature_c=[min(temps), max(temps)],
                flags=flags, sha256=hashlib.sha256(binary).hexdigest(), cases=cases)


def compare(base, run):
    for key in ("protocol", "model", "governor", "output", "hz", "renderer", "driver"):
        if base[key] != run[key]:
            raise ValueError(f"Incompatible {key}")
    lines = [f"Compared with {base['revision']}   negative time deltas are faster"]
    for key in ("kernel", "mesa", "compiler", "sdl", "flags"):
        if base[key] != run[key]:
            lines.append(f"WARNING changed {key}: {base[key]} -> {run[key]}")
    for scene in SCENES:
        a, b = base["cases"][scene], run["cases"][scene]
        if any(a[k] != b[k] for k in ("hash", "frames", "vsync")):
            raise ValueError(f"Replay mismatch for {scene}")
        deltas = " ".join(f"{k} {b[k]:.3f} ({100*(b[k]/a[k]-1):+.1f}%)"
                          for k in ("mean_ms", "p95_ms", "fps", "cpu_pct", "peak_kib", "uploaded_pixels")
                          if a.get(k) and (scene != "idle" or k != "cpu_pct"))
        if scene == "idle":
            deltas += f" CPU {a['cpu_pct']:.4f}% -> {b['cpu_pct']:.4f}% 0 uploads"
        lines.append(f"{scene:10} {deltas}")
    return "\n".join(lines)


def capture(exe, compiler, host, key):
    root = Path("build/logs/pi3-hdmi")
    root.mkdir(parents=True, exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix=datetime.now(timezone.utc).strftime("%Y%m%d-%H%M%S-"), dir=root))
    print(folder, flush=True)
    binary = Path(exe).read_bytes()
    prefix = Path("build/toolchains/arm64-sysroot/sdl-prefix").read_text().strip()
    command = shlex.join(["sh", "-c", (HERE / "pi3.sh").read_text(), "amber8",
                          hashlib.sha256(binary).hexdigest(), prefix])
    ssh = ["ssh", "-oBatchMode=yes", "-oStrictHostKeyChecking=yes"]
    if sys.platform == "darwin":
        ssh.append("-oUseKeychain=yes")
    if key:
        ssh += ["-oIdentitiesOnly=yes", "-i", key]
    revision = subprocess.check_output(["git", "describe", "--tags", "--always", "--dirty"], text=True).strip()
    version = subprocess.check_output([compiler, "--version"], text=True).splitlines()[0]
    raw = folder / "trials.txt"
    with raw.open("xb") as stream:
        subprocess.run(ssh + ["--", host, command], input=binary, stdout=stream, check=True)
    run = parse(raw.read_text(), binary, version, revision)
    run["presentation"] = "automatic" if Path(exe).name=="auto-hdmi" else "manual"
    run["captured_utc"] = datetime.now(timezone.utc).isoformat(timespec="seconds")
    (folder / "summary.json").write_text(json.dumps(run, indent=2) + "\n")
    refs = HERE / "pi3"
    latest = (refs / "latest.txt").read_text().strip()
    reports = [compare(json.loads((refs / name).read_text()), run)
               for name in dict.fromkeys(["rc3.json", latest])]
    report = "\n".join(reports)
    print(report)
    (folder / "comparison.txt").write_text(report + "\n")


if __name__ == "__main__":
    capture(*sys.argv[1:])

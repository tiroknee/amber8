"""Fast fixture checks without timing thresholds or a connected board."""
import json
from pathlib import Path
import subprocess
import sys
from run import CASES, validate, validate_display
from compare import compare
from repeat import summarize
import pi3


def check_samples(binary, display=None):
    stats = summarize(list(range(1, 301)))
    assert stats == dict(mean_ms=150.5, median_ms=150.5, p95_ms=285, p99_ms=297)
    hashes = set()
    for exe in (binary, display):
        if exe is None:
            continue
        row = json.loads(subprocess.check_output([exe, "dashboard", "0", "--samples"]))
        assert row["frames"] == row["last_tick"] == 300
        assert abs(summarize(row["samples_ms"])["p95_ms"] - row["p95_ms"]) < .0001
        hashes.add(row["hash"])
        for scene, target in (("idle", "0"), ("terminal", "30")):
            assert subprocess.run([exe, scene, target, "--samples"]).returncode == 2
        overlay = json.loads(subprocess.check_output([exe, "overlay", "0", "--samples"]))
        assert overlay["frames"] == 300 and overlay["hash"] == "d6ecb8c5"
    assert len(hashes) == 1


def check_suite(binary, display=None):
    def sample(scene):
        output = subprocess.check_output([binary, scene, "0"])
        row = json.loads(output)
        assert row["scene"] == scene and row["target"] == 0
        assert row["last_tick"] == row["frames"] == 600
        assert row["fps"] > 0 and row["p95_ms"] > 0 and row["peak_kib"] > 0
        if display:
            shown = json.loads(subprocess.check_output([display, scene, "0"]))
            assert shown["hash"] == row["hash"] and shown["frames"] == 600
            assert shown["driver"] == "dummy" and shown["vsync"] == 0
            if scene == "dashboard":
                assert 0 < shown["upload_pct"] < 100
            else:
                assert shown["upload_pct"] == 100
            try:
                validate_display(shown)
            except ValueError:
                pass
            else:
                raise AssertionError("Accepted dummy output as a physical display")
        return row["hash"]

    hashes = set()
    for name, rate in CASES:
        if name == "idle" or rate:
            continue
        digest = sample(name)
        assert digest == sample(name) and digest not in hashes
        hashes.add(digest)
    assert subprocess.run([binary, "terminal", "45"]).returncode != 0


def check_accounting():
    rows = []
    for scene, rate in CASES:
        frames = 0 if scene == "idle" else (rate or 60)*10
        rows.append(dict(scene=scene, target=rate, frames=frames, last_tick=600,
                         seconds=10, fps=frames/10, peak_kib=2048, skipped=0, late=0))
    rows[1].update(frames=149, fps=14.9, skipped=1, late=2)
    rows[4].update(seconds=0.003335, fps=179916.790)
    validate(rows)
    for broken in (rows[:-1], [rows[0], dict(rows[1], skipped=0), *rows[2:]]):
        try:
            validate(broken)
        except ValueError:
            continue
        raise AssertionError("accepted incomplete trial")

    metadata = dict(hardware="fixture", os="test", compiler="test", version=1,
                    resolution=[640, 360], before=[], after=[], executable_bytes=1, sha256="test")
    base = dict(metadata, mode="quiet", cases=[dict(r, hash="1234", cpu_pct=1, p95_ms=2) for r in rows])
    screen = dict(metadata, mode="display", cases=[
        dict(r, driver="kmsdrm", renderer="opengl", output=[1280, 720], hz=60,
             vsync=int(bool(r["target"]) or r["scene"] == "idle"),
             upload_pct=100 if r["frames"] else 0, upload_ms=1, compose_ms=2, present_ms=3)
        for r in base["cases"]])
    assert "all 17 cases" in compare(base, screen)
    screen["cases"][1]["hash"] = "5678"
    try:
        compare(base, screen)
    except ValueError as exc:
        assert "Endpoint mismatch" in str(exc)
    else:
        raise AssertionError("accepted different frames at the same tick")
    screen["cases"][1]["last_tick"] = 596
    assert "all 16 cases" in compare(base, screen)


def check_hdmi():
    def sample(scene):
        frames = 0 if scene == "idle" else 300
        row = dict(scene=scene, hash="12345678", target=0, last_tick=frames, frames=frames,
                   driver="kmsdrm", renderer="opengl", sdl=3002010, hz=60, output=[1280, 720],
                   vsync=int(not frames), uploaded_pixels=640*360*frames,
                   upload_pct=100 if frames else 0, upload_ms=0, compose_ms=0, present_ms=0,
                   seconds=.3 if frames else 10, fps=1000 if frames else 0,
                   peak_kib=20000, cpu_pct=0, p95_ms=1 if frames else 0)
        if frames:
            row["samples_ms"] = [1]*frames
        return json.dumps(row)

    state = "ondemand\nthrottled=0x50000\ntemp=45.0'C\n"
    raw = "Pi 3\nLinux\nMesa\n" + state + "".join(
        sample(scene) + "\n" + state for scene in pi3.SCENES*3)
    def parse(text):
        return pi3.parse(text, b"test", "c++", "fixture")
    base = parse(raw)
    changed = parse(raw)
    changed["cases"]["game"]["mean_ms"] = .75
    assert "-25.0%" in pi3.compare(base, changed)
    for invalid in (raw.replace("opengl", "software"), raw.replace("720", "721"),
                    raw.replace("0x50000", "0x50001"), raw.replace("12345678", "abcd", 1),
                    raw[:-len(state)]):
        try:
            parse(invalid)
        except ValueError:
            continue
        raise AssertionError("Accepted incompatible Pi 3 measurements")
    changed["cases"]["game"]["hash"] = "deadbeef"
    try:
        pi3.compare(base, changed)
    except ValueError:
        return
    raise AssertionError("Compared different game pixels")


if __name__ == "__main__":
    check_hdmi()
    check_accounting()
    check_samples(*map(Path, sys.argv[1:]))
    check_suite(*map(Path, sys.argv[1:]))
    print("Standard benchmark replay and accounting passed")

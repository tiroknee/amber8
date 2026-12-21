"""Fast fixture checks without timing thresholds or a connected board."""
import json
from pathlib import Path
import subprocess
import sys
from run import CASES, validate, validate_display
from compare import compare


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


if __name__ == "__main__":
    check_accounting()
    check_suite(*map(Path, sys.argv[1:]))
    print("Standard benchmark replay and accounting passed")

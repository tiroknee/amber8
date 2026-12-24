"""Record isolated uncapped trials with every timed sample, without replacing v1 reports."""
import hashlib
import json
from pathlib import Path
import platform
import statistics
import subprocess
import sys


def summarize(samples):
    ordered = sorted(samples)
    n = len(ordered)
    if n != 300 or not all(0 <= t < float("inf") for t in ordered):
        raise ValueError("Expected 300 finite nonnegative frame times")
    return {"mean_ms": statistics.mean(samples), "median_ms": statistics.median(samples),
            "p95_ms": ordered[284], "p99_ms": ordered[296]}


def record(folder, binaries):
    folder.mkdir(parents=True, exist_ok=False)
    hashes = {}
    rows = []
    for binary in binaries:
        executable = binary.read_bytes()
        metadata = dict(binary=binary.name, bytes=len(executable), host=platform.platform(),
                        sha256=hashlib.sha256(executable).hexdigest())
        for scene in ("terminal", "dashboard", "animation", "game"):
            for trial in range(1, 4):
                raw = subprocess.check_output([binary.resolve(), scene, "0", "--samples"])
                file = folder / f"{binary.name}-{scene}-{trial}.json"
                with file.open("xb") as stream:
                    stream.write(raw)
                row = json.loads(raw)
                if (row["scene"] != scene or row["target"] != 0 or
                        row["frames"] != 300 or row["last_tick"] != 300 or
                        row["hash"] != hashes.setdefault(scene, row["hash"])):
                    raise ValueError(f"Replay mismatch in {file}")
                times = row.pop("samples_ms")
                rows.append({**metadata, **row, **summarize(times), "trial": trial})
    (folder / "summary.json").write_text(json.dumps(rows, indent=2) + "\n")


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit("Usage: repeat.py NEW_OUTPUT_DIRECTORY SUITE [DISPLAY]")
    record(Path(sys.argv[1]), list(map(Path, sys.argv[2:])))

"""Check a complete three-trial SDL renderer matrix and summarize its timings."""
from pathlib import Path
import json
from statistics import mean, median
import sys


def metrics(samples):
    values = sorted(samples)
    if len(values) != 300 or values[0] < 0:
        raise ValueError("Expected 300 nonnegative samples")
    return dict(mean=mean(values), median=median(values), p95=values[284], p99=values[296])


def parse(path, trial, renderer):
    header, *lines = path.read_text().splitlines()
    marker, video, actual, width, height, hz, sync, version = header.split()
    if marker != "#" or actual != renderer or sync != "0":
        raise ValueError(f"Unexpected renderer or VSync in {path}")
    config = (video, int(width), int(height), float(hz), int(version))
    rows = {}
    for line in lines:
        number, fmt, access, parts, alpha, blend, cpu, rss, *raw = line.split()
        key = (fmt, access, int(parts), int(alpha), int(blend))
        if int(number) != trial or key in rows:
            raise ValueError(f"Wrong trial or duplicate case in {path}")
        samples = [[int(t)/1e6 for t in frame.split(",")] for frame in raw]
        if any(len(frame) != 3 for frame in samples):
            raise ValueError(f"Invalid stage count in {path}")
        row = dict(cpu_pct=float(cpu), peak_kib=int(rss))
        for stage, values in zip(("upload", "compose", "present"), zip(*samples)):
            row[stage] = metrics(values)
        row["total"] = metrics([sum(frame) for frame in samples])
        rows[key] = row
    expected = {(f, a, n, 0, 0) for f in ("X", "A") for a in ("static", "stream")
                for n in (0, 1, 16)} | {("A", "stream", 0, 1, b) for b in (0, 1)}
    if rows.keys() != expected:
        raise ValueError(f"Incomplete matrix in {path}")
    return config, rows


def report(folder, drivers):
    reference = None
    data = []
    print("renderer fmt access parts alpha blend upload compose present total p95 p99 CPU% KiB")
    for driver in drivers:
        trials = []
        for t in (1, 2, 3):
            config, rows = parse(folder / f"{driver}-{t}.raw", t, driver)
            if reference is None:
                reference = config
            if config != reference:
                raise ValueError("Output configuration changed between runs")
            trials.append(rows)
        for key in sorted(trials[0]):
            cases = [trial[key] for trial in trials]
            summary = [median(c[stage]["mean"] for c in cases)
                       for stage in ("upload", "compose", "present", "total")]
            summary += [median(c["total"][stat] for c in cases) for stat in ("p95", "p99")]
            print(driver, *key, *(f"{x:.3f}" for x in summary),
                  round(median(c["cpu_pct"] for c in cases), 1), median(c["peak_kib"] for c in cases))
            data.append(dict(renderer=driver, case=key, trials=cases))
    return dict(output=reference, results=data)


if __name__ == "__main__":
    folder = Path(sys.argv[1])
    result = report(folder, sys.argv[2:] or ["opengl", "opengles2"])
    (folder / "summary.json").write_text(json.dumps(result, indent=2) + "\n")

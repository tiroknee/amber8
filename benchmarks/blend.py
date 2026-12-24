"""Summarize matched synthetic fill trials. Input times are nanoseconds per fill."""
import csv
from pathlib import Path
from statistics import mean, median
import sys


def summarize(paths):
    checks = {}
    rows = {}
    for path in paths:
        with path.open() as stream:
            for trial, width, height, pitch, flat, method, checksum, *values in csv.reader(stream):
                case = (width, height, pitch, flat)
                key = (case, trial, method in ("twice", "combined"))
                if checks.setdefault(key, checksum) != checksum:
                    raise ValueError(f"Pixel mismatch for {key} in {path}")
                samples = sorted(map(float, values))
                if len(samples) != 300 or not all(0 <= x < float("inf") for x in samples):
                    raise ValueError(f"Bad sample set for {key} in {path}")
                trials = rows.setdefault((*case, method), {})
                if trial in trials:
                    raise ValueError(f"Duplicate trial for {key} in {path}")
                trials[trial] = mean(samples), median(samples), samples[284], samples[296]
    if not rows:
        raise ValueError("No measurements")
    print("width height stride flat method mean_ns median_ns p95_ns p99_ns")
    for case, trials in rows.items():
        if set(trials) != {"1", "2", "3"}:
            raise ValueError(f"Missing trials for {case}")
        print(*case, *(f"{median(values):.2f}" for values in zip(*trials.values())))


if __name__ == "__main__":
    summarize(map(Path, sys.argv[1:]))

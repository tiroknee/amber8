"""Summarize three measured upload trials in microseconds per frame."""
from pathlib import Path
from statistics import median, mean
import sys

patterns = ["gaps", "sparse", "tiled", "bands"]
modes = ["manual", "auto", "full"]
rows = {}
for line in Path(sys.argv[1]).read_text().splitlines():
    trial, pattern, mode, calls, pixels, upload, *frames = map(int, line.split())
    key = (trial, pattern, mode)
    if key in rows or len(frames) != 300 or min(frames) < 0 or not 300 <= calls <= 4800:
        raise ValueError("Invalid upload trial")
    times = sorted(ns / 1000 for ns in frames)
    rows[key] = (calls/300, pixels/300, upload/300000, mean(times), median(times), times[284], times[296])
if len(rows) != 36:
    raise ValueError("Incomplete upload trials")
print("pattern mode calls pixels upload mean median p95 p99")
for i, pattern in enumerate(patterns):
    for j, mode in enumerate(modes):
        trials = [rows[t, i, j] for t in (1, 2, 3)]
        print(pattern, mode, *(f"{median(v):.3f}" for v in zip(*trials)))

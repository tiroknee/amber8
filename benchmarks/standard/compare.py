"""Summarize the two successive passes without modifying published results."""
import json
from pathlib import Path

from run import validate, validate_display


def compare(headless, display):
    for field in ("hardware", "os", "compiler", "resolution", "version"):
        if headless[field] != display[field]:
            raise ValueError(f"Different {field} in the two passes")
    if (headless["mode"], display["mode"]) != ("quiet", "display"):
        raise ValueError("Expected quiet headless and HDMI reports")
    for result in (headless, display):
        validate(result["cases"])
    rows = list(zip(headless["cases"], display["cases"]))
    same = 0
    for a, b in rows:
        validate_display(b)
        if a["last_tick"] == b["last_tick"]:
            if a["hash"] != b["hash"]:
                raise ValueError(f"Endpoint mismatch for {a['scene']} at {a['target']}")
            same += 1
    modes = {(r["driver"], r["renderer"], *r["output"], r["hz"]) for _, r in rows}
    if len(modes) != 1:
        raise ValueError("Output changed during the display run")
    driver, renderer, w, h, hz = modes.pop()
    lines = [
        f"# {headless['hardware']} · Headless and HDMI",
        "",
        f"{headless['os']} · {headless['compiler']} · {driver} / {renderer} · {w} × {h} at {hz:g} Hz",
        "",
        f"Final canvas hashes matched for all {same} cases ending on the same simulation tick. "
        f"Skipped frames left {len(rows)-same} cases at different ticks.",
        "",
        "## Change when enabling HDMI",
        "",
        "CPU change is in percentage points of one core. Peak memory change is in MiB. "
        "Rates count draws or SDL submissions per second. Max runs disable VSync.",
        "",
        "| Scene | Target | Draws/s | Submissions/s | CPU change | Peak MiB change |",
        "| --- | ---: | ---: | ---: | ---: | ---: |",
    ]
    def label(r):
        rate = r["target"] or ("—" if r["scene"] == "idle" else "Max")
        return f"| {r['scene'].title()} | {rate} |"

    for a, b in rows:
        delta = round(b["cpu_pct"]-a["cpu_pct"], 2) or 0.0
        lines.append(f"{label(a)} {a['fps']:.2f} | {b['fps']:.2f} | "
                     f"{delta:+.2f} | {(b['peak_kib']-a['peak_kib'])/1024:+.2f} |")
    lines += ["", "## Mean time per SDL submission", "",
              "Upload area is the percentage of the texture sent per frame. "
              "The times below include blocking inside SDL calls.", "",
              "| Scene | Target | Upload area | Upload ms | Compose ms | Present ms | Total ms |",
              "| --- | ---: | ---: | ---: | ---: | ---: | ---: |"]
    for _, b in rows[1:]:
        stages = [b[k] for k in ("upload_ms", "compose_ms", "present_ms")]
        lines.append(f"{label(b)} {b['upload_pct']:.1f}% | " +
                     " | ".join(f"{v:.2f}" for v in [*stages, sum(stages)]) + " |")
    for title, result in (("Headless", headless), ("Fullscreen HDMI", display)):
        lines += ["", f"## {title}", "",
                  f"Before and after readings were {', '.join(result['before'])} and {', '.join(result['after'])}.",
                  "", "| Scene | Target | Rate | CPU | Peak MiB | p95 ms | Late | Skipped |",
                  "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"]
        for r in result["cases"]:
            misses = f"{r['late']} | {r['skipped']}" if r["target"] else "— | —"
            p95 = f"{r['p95_ms']:.3f}" if r["frames"] else "—"
            lines.append(f"{label(r)} {r['fps']:.2f} | {r['cpu_pct']:.3f}% | "
                         f"{r['peak_kib']/1024:.2f} | {p95} | {misses} |")
        lines += ["", f"Executable size {result['executable_bytes']:,} bytes · SHA-256 `{result['sha256']}`"]
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    root = Path("build/benchmarks/standard")
    report = compare(*(json.loads((root / name).read_text())
                       for name in ("zero.quiet.json", "hdmi.json")))
    path = root / "comparison.md"
    path.write_text(report)
    print(path)

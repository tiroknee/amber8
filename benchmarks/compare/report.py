import json
from pathlib import Path
from statistics import median

folder = Path("build/benchmarks/compare")
data = json.loads((folder/"results.json").read_text())
host = data["host"]
lines = ["# RNET software rendering", "",
         f"{host['model'] or host['arch']} · {host['os']} · {host['compiler'].splitlines()[0]}",
         "", f"{host['trials']} trials per cell, {host['duration']} s paced runs, 30 warmups. "
         "Medians of trial statistics except worst peak CPU, peak RSS and allocation counts.",
         "", "Engine | Mode | FPS | Core % | Peak % | Draw % | RSS KiB | Peak KiB | Start ms | Median µs | p95 µs | p99 µs | Input p95 µs | C++ new | Frames",
         "---|"*14+"---"]
for engine in host["binaries"]:
    for mode in ("idle","active","partial","full"):
        group = [r for r in data["rows"] if r["engine"]==engine and r["mode"]==mode]
        row = [engine,mode]
        for key in ("fps","cpu_pct","peak_pct","draw_cpu_pct","rss_kib","peak_kib","start_ms",
                    "median_us","p95_us","p99_us","input95_us","new_calls","frames"):
            stat = max if key in ("peak_pct","peak_kib","new_calls") else median
            row.append(f"{stat(r[key] for r in group):.3f}" if key in group[0] else "—")
        lines.append(" | ".join(row))
lines += ["","Engine | Stripped process bytes | Visible linked files (bytes)", "---|---:|---:"]
for engine,binary in host["binaries"].items():
    lines.append(f"{engine} | {binary['bytes']} | {binary['visible_library_bytes'] or 'unknown'}")
lines += ["", "One 921,600-byte framebuffer per process. Linked files can be shared. "
          "See results.json for linker inventory and thermal samples. "
          "Only final RGB frames compared. No screen presentation or physical input measured.",
          "", "Idle and active poll at 30 Hz. Partial and full run uncapped. "
          "See benchmarks/compare/README.md for methodology, licenses and limitations.", ""]
for engine in host["binaries"]:
    lines.append(f"![{engine}]({engine}-full.png)")
(folder/"report.md").write_text("\n".join(lines)+"\n")
print(folder/"report.md")

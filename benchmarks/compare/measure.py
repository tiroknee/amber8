"""Fresh processes, rotating trial order, offline RGB parity and machine inventory."""
import csv
import datetime
import hashlib
import json
import os
import platform
import shutil
import struct
import subprocess as sp
import sys
import time
import zlib
from pathlib import Path

dest = Path("build/benchmarks/compare")
dest.mkdir(exist_ok=True)
mac = sys.platform == "darwin"


def read(path):
    p = Path(path)
    return p.read_text().strip().strip("\0") if p.exists() else None


def command(*args):
    if shutil.which(args[0]):
        result = sp.run(args, stdout=sp.PIPE, stderr=sp.DEVNULL, text=True)
        if not result.returncode:
            return result.stdout.strip()


def system():
    if mac:
        return None
    fields = list(map(int, read("/proc/stat").splitlines()[0].split()[1:9]))
    return sum(fields), fields[3]+fields[4]


def png(rgb):
    def chunk(name, data):
        return struct.pack(">I", len(data))+name+data+struct.pack(">I", zlib.crc32(name+data))
    rows = b"".join(b"\0"+rgb[i:i+1920] for i in range(0,len(rgb),1920))
    return (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",640,360,8,2,0,0,0))
            +chunk(b"IDAT",zlib.compress(rows))+chunk(b"IEND",b""))


def run(engine, mode, trial):
    before = system()
    start = time.monotonic_ns()
    with sp.Popen(["build/benchmarks/cmp-"+engine, mode, str(seconds)], stdout=sp.PIPE) as proc:
        if proc.stdout.readline()!=b"ready\n":
            raise RuntimeError(engine)
        startup = (time.monotonic_ns()-start)/1e6
        metrics = json.loads(proc.stdout.readline())
        after = system()
        pixels = proc.stdout.read()
        if proc.wait() or len(pixels)!=640*360*3:
            raise RuntimeError((engine,mode))
    digest = hashlib.sha256(pixels).hexdigest()
    if hashes.setdefault(mode,digest)!=digest:
        raise ValueError(f"RGB mismatch {engine} {mode} trial {trial}")
    (dest/f"{engine}-{mode}.png").write_bytes(png(pixels))
    busy = None
    if before and after[0]>before[0]:
        busy = 100*(1-(after[1]-before[1])/(after[0]-before[0]))
    return dict(engine=engine,mode=mode,trial=trial,start_ms=startup,system_pct=busy,
                temp_mC=read("/sys/class/thermal/thermal_zone0/temp"),
                throttled=command("vcgencmd","get_throttled"),rgb=digest,**metrics)


engines = sys.argv[1:]
seconds = max(1,int(os.getenv("DURATION","3")))
trials = max(1,int(os.getenv("TRIALS","3")))
info = dict(utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),os=platform.platform(), arch=platform.machine(), compiler=command(os.getenv("CXX","c++"),"--version"),
            model=read("/proc/device-tree/model") or command("sysctl","-n","machdep.cpu.brand_string"),
            memory=command("sysctl","-n","hw.memsize") if mac else read("/proc/meminfo").splitlines()[0],
            governor=read("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor"),
            distro=read("/etc/os-release"), initial_temp_mC=read("/sys/class/thermal/thermal_zone0/temp"),
            initial_throttled=command("vcgencmd","get_throttled"),duration=seconds,trials=trials,
            lvgl="9.2.2" if "lvgl" in engines else None,
            revision=command("git","rev-parse","HEAD") or os.getenv("REVISION"),
            sdl=command("pkg-config","--modversion","sdl3") or command("brew","list","--versions","sdl3"),
            binaries={})
for engine in engines:
    binary = "build/benchmarks/cmp-"+engine
    stripped = dest/(engine+".stripped")
    sp.run(["strip","-o",stripped,binary],check=True)
    deps = command("otool","-L",binary) if mac else command("ldd",binary)
    paths = {Path(t) for t in (deps or "").split() if t.startswith("/") and Path(t).is_file()}
    info["binaries"][engine] = dict(bytes=stripped.stat().st_size, dependencies=deps,
        visible_library_bytes=sum(p.stat().st_size for p in paths) if paths else None)

hashes = {}
rows = []
for trial in range(trials):
    shift = trial%len(engines)
    for mode in ("full","partial","idle","active"):
        for engine in engines[shift:]+engines[:shift]:
            print(trial+1,mode,engine,flush=True)
            rows.append(run(engine,mode,trial+1))
(dest/"results.json").write_text(json.dumps(dict(host=info,rows=rows),indent=2)+"\n")
with (dest/"results.csv").open("w",newline="") as f:
    writer = csv.DictWriter(f, fieldnames=rows[0].keys())
    writer.writeheader()
    writer.writerows(rows)

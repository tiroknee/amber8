"""Pi cross-build snapshots, ARM64 smoke test and Zero W QEMU/deployment."""
import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import tarfile
import subprocess as sp
import sys
import tempfile
import time

OUT = Path("build/pi")
ROOT = Path("build/toolchains/pi-sysroot")
APP = OUT / "showroom"
PASS = "AMBER8-ZERO-PASS"
ARM64 = Path("build/arm64")
ARM64_ROOT = Path("build/toolchains/arm64-sysroot")


def ssh(host, key):
    return ["ssh", "-C", "-oBatchMode=yes", "-oStrictHostKeyChecking=yes",
            *(["-i", key] if key else []), "--", host]


def setup(host, key):
    snapshot(host, key, ROOT, OUT, "pi-snapshot.sh")


def snapshot(host, key, root, output, script, prefix=None):
    args = ["sh", "-s"] if prefix is None else ["sh", "-s", "--", prefix]
    root.parent.mkdir(parents=True, exist_ok=True)
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output) as tmp:
        base = Path(tmp)
        with (base / "inputs.tar").open("wb") as out:
            sp.run(ssh(host, key) + [shlex.join(args)],
                   input=Path(__file__).with_name(script).read_bytes(), stdout=out, check=True)
        new = base / "root"
        new.mkdir()
        with tarfile.open(base / "inputs.tar") as archive:
            archive.extractall(new, filter="data")
        if prefix is not None:
            (new / "sdl-prefix").write_text(prefix)
            (new / "host").write_text(host)
        (new / ".ready").touch()
        if root.exists():
            root.rename(base / "old")
        new.rename(root)


def setup_arm64(host, key, prefix):
    previous = ARM64_ROOT / "host"
    if not prefix and previous.exists() and previous.read_text() == host:
        prefix = (ARM64_ROOT / "sdl-prefix").read_text()
    snapshot(host, key, ARM64_ROOT, ARM64, "arm64-snapshot.sh", prefix or "/usr")


def test_arm64(host, key):
    prefix = (ARM64_ROOT / "sdl-prefix").read_text()
    for name in ("showroom", "test-renderer"):
        run_arm64_test(host, key, prefix, ARM64 / name)


def run_arm64_test(host, key, prefix, path):
    binary = path.read_bytes()
    digest = hashlib.sha256(binary).hexdigest()
    script = """
set -eu
exe=$(mktemp)
trap 'rm -f "$exe"' EXIT
cat > "$exe"
echo "$1  $exe" | sha256sum -c --quiet
chmod 700 "$exe"
lib="$2/lib/aarch64-linux-gnu"
export LD_LIBRARY_PATH="$lib:$lib/pulseaudio${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software "$exe" --test
"""
    command = shlex.join(["sh", "-c", script, "amber8", digest, prefix])
    sp.run(ssh(host, key) + [command], input=binary, check=True)


def initramfs(binary):
    with tempfile.TemporaryDirectory(dir=OUT) as tmp:
        root = Path(tmp)
        for name in ("dev", "sys", "tmp", "proc", "lib"):
            (root / name).mkdir()
        for pattern in ("lib/ld-linux*", "lib/**/*.so*", "usr/lib/**/*.so*"):
            for lib in ROOT.glob(pattern):
                target = root / "lib" / lib.name
                if not target.exists():
                    os.link(lib, target)
        os.link(ROOT / "usr/bin/busybox", root / "busybox")
        (root / "showroom").write_bytes(binary)
        (root / "showroom").chmod(0o755)
        shutil.copyfile("tools/pi/pi-init.sh", root / "init")
        (root / "init").chmod(0o755)
        files = sorted(str(p.relative_to(root)) for p in root.rglob("*"))
        with (OUT / "init.cpio").open("wb") as out:
            sp.run(["cpio", "-o", "-H", "newc"], cwd=root, check=True,
                   input=("\n".join(files)+"\n").encode(), stdout=out)


def check_flight(log):
    rows = [json.loads(line) for line in log.splitlines() if line.startswith('{"moving"')]
    if ([(r["moving"], r["sample"]) for r in rows] != [(0, 0), (0, 1), (1, 0), (1, 1)]
            or any(r["budget"] != 85 or r["presents"] < 1 for r in rows)
            or rows[0]["x"] != rows[1]["x"] or rows[3]["x"] >= rows[2]["x"]):
        raise SystemExit("Incomplete hover or westbound flight in QEMU")


def test():
    binary = APP.read_bytes()
    digest = hashlib.sha256(binary).hexdigest()
    initramfs(binary)
    boot = ROOT / "boot/firmware"
    dtb = OUT / "zero.dtb"
    shutil.copyfile(boot / "bcm2708-rpi-zero-w.dtb", dtb)
    # QEMU lacks the BCM2835 power domains. Dedicate PL011 to the console.
    for node in ("watchdog@7e100000", "mmcnr@7e300000", "serial@7e201000/bluetooth",
                 "serial@7e215040"):
        sp.run(["fdtput", "-t", "s", dtb, "/soc/" + node, "status", "disabled"], check=True)
    sp.run(["fdtput", "-t", "s", dtb, "/aliases", "serial0", "/soc/serial@7e201000"], check=True)
    sp.run(["fdtput", "-d", dtb, "/aliases", "serial1"], check=True)
    cmd = ["qemu-system-arm", "-M", "raspi0", "-kernel", boot / "kernel.img",
           "-dtb", dtb, "-initrd", OUT / "init.cpio", "-display", "none",
           "-icount", "shift=4,sleep=off", "-serial", "stdio", "-monitor", "none", "-nic", "none", "-no-reboot",
           "-append", "console=ttyAMA0,115200 panic=-1"]
    log = Path("build/logs/qemu.log")
    log.parent.mkdir(parents=True, exist_ok=True)
    with log.open("wb") as out, sp.Popen(cmd, stdin=sp.DEVNULL, stdout=out, stderr=sp.STDOUT) as vm:
        try:
            for _ in range(1200):
                data = log.read_bytes().decode(errors="replace")
                if PASS in data.splitlines():
                    check_flight(data)
                    (OUT / "tested.sha256").write_text(digest)
                    print(PASS, digest)
                    return
                if "Kernel panic" in data or vm.poll() is not None:
                    break
                time.sleep(.25)
            raise SystemExit(f"QEMU check failed. See {log}\n{data[-1200:]}")
        finally:
            vm.terminate()


def deploy(host, key):
    binary = APP.read_bytes()
    digest = hashlib.sha256(binary).hexdigest()
    if digest != (OUT / "tested.sha256").read_text():
        raise SystemExit("Binary changed since QEMU test")
    mode = {"1": "flight", "compare": "compare"}.get(os.getenv("PI_FLIGHT"), "normal")
    script = Path("tools/pi/pi-deploy.sh").read_text()
    command = shlex.join(["sh", "-c", script, "amber8", digest, mode])
    sp.run(ssh(host, key) + [command], input=binary, check=True)


if __name__ == "__main__":
    {"setup": setup, "test": test, "deploy": deploy,
     "setup-arm64": setup_arm64, "test-arm64": test_arm64}[sys.argv[1]](*sys.argv[2:])

"""Build inputs, offline QEMU check and binary-only deployment for the Zero W."""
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


def ssh(host, key):
    return ["ssh", "-C", "-oBatchMode=yes", "-oStrictHostKeyChecking=yes",
            *(["-i", key] if key else []), "--", host]


def setup(host, key):
    ROOT.parent.mkdir(parents=True, exist_ok=True)
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT) as tmp:
        base = Path(tmp)
        with (base / "inputs.tar").open("wb") as out:
            sp.run(ssh(host, key) + ["sh -s"],
                   input=Path("tools/pi/pi-snapshot.sh").read_bytes(), stdout=out, check=True)
        new = base / "root"
        new.mkdir()
        with tarfile.open(base / "inputs.tar") as archive:
            archive.extractall(new, filter="data")
        (new / ".ready").touch()
        if ROOT.exists():
            ROOT.rename(base / "old")
        new.rename(ROOT)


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
    {"setup": setup, "test": test, "deploy": deploy}[sys.argv[1]](*sys.argv[2:])

"""Build deterministic Amber8 distributions or verify their extracted contents."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo
import os
import re
import shlex
import shutil
import subprocess
import sys

api = [sys.executable, "tests/core/api.py"]
version = re.search(r'string = "([0-9A-Za-z.-]+)"', Path("include/amber8/version.hpp").read_text())[1]
output = Path("build/release") / version
bundles = ("core", "sdl3")


def stage(root, bundle, revision):
    files = ["examples/status/main.cpp"]
    if bundle == "sdl3":
        files += ["examples/sdl3/main.cpp", "backends/sdl3/display.hpp",
                  "backends/sdl3/input.hpp", "backends/sdl3/input_wait.hpp",
                  "backends/sdl3/options.hpp", "backends/amber8/sdl3.hpp"]
    for name in files:
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(name, root / name)
    subprocess.run(api + ["--package", str(root)], check=True)
    if bundle == "sdl3":
        (root / "include/amber8/sdl3.hpp").write_text(
            '#pragma once\n#include "../../backends/amber8/sdl3.hpp"\n')
    shutil.copy("include/amber8/LICENSE", root / "LICENSE")
    (root / "REVISION").write_text(revision + "\n")
    (root / "VERSION").write_text(version + "\n")
    return {p.relative_to(root).as_posix(): p.read_bytes()
            for p in sorted(root.rglob("*")) if p.is_file()}


def exercise(root, bundle):
    compiler, includes, libs = map(shlex.split, sys.argv[2:])
    compiler += ["-std=c++17", "-Iinclude"]
    subprocess.run(compiler + includes + ["-c","src/typography.cpp","-o","type.o"],cwd=root,check=True)
    compiler += ["type.o"]
    subprocess.run(compiler + ["examples/status/main.cpp", "-o", "status"] + libs, cwd=root, check=True)
    subprocess.run(["./status"], cwd=root, check=True)
    subprocess.run(api + ["--check-status", str(root)], check=True)
    if bundle == "core":
        if (root / "backends").exists() or (root / "include/amber8/sdl3.hpp").exists():
            sys.exit("Core unexpectedly includes SDL3")
        return
    guide = (root / "docs/RC4-API.md").read_text()
    example = re.search(r"```cpp\n(.*?)\n```", guide, re.DOTALL)
    if not example:
        sys.exit("Missing SDL3 usage example")
    (root / "effects.cpp").write_text(example[1])
    for source in ("examples/sdl3/main.cpp", "effects.cpp"):
        subprocess.run(compiler + includes + [source, "-o", "frame"] + libs, cwd=root, check=True)
        subprocess.run(["./frame"], cwd=root, check=True,
                       env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_RENDER_DRIVER="software"))
        print(f"SDL3 software presentation passed for {source}")


def main():
    if sys.argv[1:2] == ["--test-stage"]:
        # Development check only. Do not stamp a revision or create release archives.
        for bundle in bundles:
            with TemporaryDirectory(dir="build") as tmp:
                root=Path(tmp)/"stage"
                stage(root,bundle,"development")
                exercise(root,bundle)
        return
    testing = sys.argv[1:2] == ["--test"]
    if subprocess.check_output(["git", "status", "--porcelain", "--untracked-files=all"]):
        sys.exit("Package from a clean commit so REVISION identifies the exact source.")
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    output.mkdir(parents=True, exist_ok=True)
    checksums = ""
    for bundle in bundles:
        path = output / f"amber8-{bundle}-{version}.zip"
        with TemporaryDirectory(dir=output) as tmp:
            files = stage(Path(tmp) / "stage", bundle, revision)
            contents = {f"{path.stem}/{name}": data for name, data in files.items()}
            if testing:
                with ZipFile(path) as archive:
                    if archive.namelist() != list(contents) or any(
                            archive.read(name) != data for name, data in contents.items()):
                        sys.exit(f"Package differs from source: {path}")
                    archive.extractall(tmp)
                exercise(Path(tmp) / path.stem, bundle)
            else:
                with ZipFile(path, "w") as archive:
                    for name, data in contents.items():
                        entry = ZipInfo(name)
                        entry.create_system = 3
                        entry.external_attr = 0o100644 << 16
                        archive.writestr(entry, data, compress_type=ZIP_DEFLATED)
        checksums += f"{sha256(path.read_bytes()).hexdigest()}  {path.name}\n"
    manifest = output / "SHA256SUMS"
    if testing:
        if manifest.read_text() != checksums:
            sys.exit("Release checksums differ")
    else:
        manifest.write_text(checksums)
    print(checksums, end="")


if __name__ == "__main__":
    main()

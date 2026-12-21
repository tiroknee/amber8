"""Build a C++17 consumer against an isolated portable header distribution."""
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

headers = "amber8 version geometry style result color canvas sprite widgets menu animation invalidation"
dependencies = "font bold symbols utf8"
compiler = shlex.split(sys.argv[1]) + shlex.split(sys.argv[2]) + ["-std=c++17", "-Iinclude"]
source = Path(__file__).parent
repository = source.parents[1]
library = repository / "include" / "amber8"

with tempfile.TemporaryDirectory(dir="build/native") as directory:
    root = Path(directory)
    target = root / "include" / "amber8"
    target.mkdir(parents=True)
    for name in (headers + " " + dependencies).split():
        shutil.copy(library / (name + ".hpp"), target)
    shutil.copy(library / "LICENSE", target)
    for name in ("api.cpp", "api_consumer.cpp"):
        shutil.copy(source / name, root)

    for name in headers.split():
        subprocess.run(compiler + ["-x", "c++", "-fsyntax-only", "-"], cwd=root,
                       input=f"#include <amber8/{name}.hpp>\n", text=True, check=True)

    for page in ("geometry", "canvas"):
        guide = (repository / f"docs/api/{page}.md").read_text()
        examples = re.findall(r"```cpp\n(.*?)\n```", guide, re.DOTALL)
        if not examples:
            sys.exit(f"No C++ examples found in the {page} guide")
        for example in examples:
            subprocess.run(compiler + ["-x", "c++", "-", "-o", "example"], cwd=root,
                           input=example, text=True, check=True)
            subprocess.run(["./example"], cwd=root, check=True)

    for mode in ("-UNDEBUG", "-DNDEBUG"):
        subprocess.run(compiler + [mode, "api.cpp", "api_consumer.cpp", "-o", "consumer"],
                       cwd=root, check=True)
        subprocess.run(["./consumer"], cwd=root, check=True)
        if mode == "-UNDEBUG":
            for kind in ("scale", "opacity", "radius", "geometry"):
                failure = subprocess.run(["./consumer", kind], cwd=root, capture_output=True)
                if failure.returncode != 90:
                    sys.exit(f"Missing debug assertion for {kind}")

    for invalid in (
        "Canvas{}.pixel(Size{2,3});",
        "Canvas{}.rect(Rect{}, ink, Scale{1});",
        "Canvas{}.line(Point{}, Point{}, ink, Opacity{1});",
        "constexpr Scale bad{256};",
        "constexpr auto bad = Rect{0,0,-1,2}.empty();",
        "constexpr auto bad = CornerRadius{3}.forSize({4,4});",
        "constexpr Opacity bad{1.1};",
    ):
        code = "#include <amber8/amber8.hpp>\nusing namespace amber8;\nvoid test() {" + invalid + "}"
        result = subprocess.run(compiler + ["-DNDEBUG", "-x", "c++", "-fsyntax-only", "-"],
                                cwd=root, input=code, text=True, capture_output=True)
        if result.returncode == 0:
            sys.exit(f"Unexpectedly compiled: {invalid}")
print("Standalone headers, linked consumer, invalid calls and debug/release validation passed")

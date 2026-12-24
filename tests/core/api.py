"""Build a C++17 consumer against an isolated portable header distribution."""
from pathlib import Path
import hashlib
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

stable = set("version geometry style input layout viewport typography result color canvas sprite widgets menu scroll text_input animation invalidation".split())
optional = {"adaptive", "effects"}
internal = {"typeface", "shapes", "font", "bold", "symbols", "utf8"}
headers = stable | optional | {"amber8"}
source = Path(__file__).resolve().parent
repository = source.parents[1]
library = repository / "include" / "amber8"
guides = ["README.md", "CHANGELOG.md", "docs/README.md", "docs/USING-AMBER8.md",
          "docs/RELEASE.md", "docs/API.md", "docs/BACKENDS.md", "docs/PERFORMANCE.md", "docs/MIGRATION.md"]
guides += sorted(str(path.relative_to(repository)) for path in (repository / "docs/api").glob("*.md"))


def stage(root):
    disk = {h.stem for h in library.glob("*.hpp")}
    if disk != headers | internal:
        sys.exit(f"Update header inventory: {disk ^ (headers | internal)}")
    includes = set(re.findall(r'^#include "(.+)\.hpp"', (library / "amber8.hpp").read_text(), re.M))
    if includes != stable:
        sys.exit(f"Unexpected umbrella header set: {includes ^ stable}")
    target = root / "include/amber8"
    target.mkdir(parents=True)
    for name in disk:
        shutil.copy(library / (name + ".hpp"), target)
    shutil.copy(library / "LICENSE", target)
    for picture in (repository / "docs/showroom").glob("*.png"):
        (root / "docs/showroom").mkdir(parents=True, exist_ok=True)
        shutil.copy(picture, root / "docs/showroom")
    documents = guides + (["docs/RC4-API.md"] if (root / "backends/amber8/sdl3.hpp").is_file() else [])
    for name in documents:
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(repository / name, root / name)

    # Compile the runtime from the staged distribution without a generator.
    for name in ("src/typography.cpp","reference/LICENSE","reference/REVISION",
                 "fonts/README.md","fonts/ANAKRON-OFL.txt","fonts/AtkinsonHyperlegibleNext.txt",
                 "fonts/AtkinsonHyperlegibleMono.txt"):
        (root/name).parent.mkdir(parents=True,exist_ok=True)
        shutil.copy(repository/name,root/name)
    generated=repository/"build/typography"
    for name in ["faces.inc", *re.findall(r'#include "([A-Za-z0-9]+.inc)"',(generated/"faces.inc").read_text())]:
        shutil.copy(generated/name,root/"src"/name)

    # The trial excludes host sources, maintenance notes and repository fixtures.
    # Preserve their labels without leaving links to files outside the trial.
    for name in documents:
        page = root / name

        def link(match):
            label, href = match.groups()
            path = href.split("#")[0]
            if not path or "://" in path or (page.parent / path).exists():
                return match.group()
            if not (repository / name).parent.joinpath(path).exists():
                sys.exit(f"Broken link in {name}: {path}")
            return f"{label} (source checkout)"

        parts = page.read_text().split("```")
        for i in range(0, len(parts), 2):
            parts[i] = re.sub(r"\[([^\]\n]+)\]\(([^)\n]+)\)", link, parts[i])
        page.write_text("```".join(parts))


def check_frames(root):
    header = b"P6\n160 56\n255\n"
    frames = []
    for name, width in (("low.ppm", 34), ("high.ppm", 102)):
        raw = (root / name).read_bytes()
        if not raw.startswith(header) or len(raw) != len(header) + 160*56*3:
            sys.exit(f"Invalid PPM in application guide: {name}")
        image = raw[len(header):]
        frames.append(image)
        expected = bytes.fromhex("89ffad") * width + bytes.fromhex("15372b") * (136-width)
        for y in range(32, 44):
            start = 3*(y*160 + 12)
            if image[start:start+len(expected)] != expected:
                sys.exit(f"Incorrect battery fill in {name} at y={y}")
    if frames[0][:32*480] != frames[1][:32*480] or bytes.fromhex("89ffad") not in frames[0][:32*480]:
        sys.exit("Missing or changing title in application guide")


def check_status(root):
    for name, expected in (
        ("before.ppm", "9c97b6607abae311fd9310fac3ab08adf3b91186923360041f6aea850f74d098"),
        ("after.ppm", "7d4c7236b9983c1dc818f0ebb15fb961762241828331b936101824bc16284b93"),
    ):
        if hashlib.sha256((root / name).read_bytes()).hexdigest() != expected:
            sys.exit(f"Status consumer pixels changed: {name}")
    print("Status consumer matched both independently reviewed frames")

if sys.argv[1:2] == ["--check-status"]:
    check_status(Path(sys.argv[2]))
    sys.exit(0)

if sys.argv[1:2] == ["--package"]:
    stage(Path(sys.argv[2]))
    sys.exit(0)

if sys.argv[1:] == ["--stage"]:
    root = Path("build") / "consumer"
    root.mkdir(parents=True, exist_ok=False)
    stage(root)
    print(f"Staged headers and documentation in {root}")
    sys.exit(0)

link = shlex.split(sys.argv[3])
compiler = shlex.split(sys.argv[1]) + shlex.split(sys.argv[2]) + ["-std=c++17", "-Iinclude"]
with tempfile.TemporaryDirectory(dir="build/native") as directory:
    root = Path(directory)
    stage(root)
    for name in sorted(headers):
        subprocess.run(compiler + ["-x", "c++", "-fsyntax-only", "-"], cwd=root,
                       input=f"#include <amber8/{name}.hpp>\n", text=True, check=True)

    total = 0
    for page in guides:
        guide = (root / page).read_text()
        examples = re.findall(r"```cpp\n(.*?)\n```", guide, re.DOTALL)
        if not examples and (page.startswith("docs/api/") or page in ("README.md", "docs/API.md", "docs/USING-AMBER8.md")):
            sys.exit(f"No C++ examples found in {page}")
        for number, example in enumerate(examples, 1):
            total += 1
            code = f'#line 1 "{page} example {number}"\n' + example
            subprocess.run(compiler + ["-x", "c++", "-", "-x", "none", "-o", "example"] + link, cwd=root,
                           input=code, text=True, check=True)
            subprocess.run(["./example"], cwd=root, check=True)
        if page == "docs/USING-AMBER8.md":
            check_frames(root)

    print(f"Verified {len(headers)} headers and {total} standalone examples including two PPM frames")
    # Preserve the first independent consumer as a source and pixel fixture.
    # It is deliberately absent from --stage so a new trial starts empty.
    shutil.copy(repository / "examples/status/main.cpp", root / "station.cpp")
    subprocess.run(compiler + ["station.cpp", "-o", "station"] + link, cwd=root, check=True)
    subprocess.run(["./station"], cwd=root, check=True)
    check_status(root)

    for name in ("api.cpp", "api_consumer.cpp"):
        shutil.copy(source / name, root)

    for mode in ("-UNDEBUG", "-DNDEBUG"):
        subprocess.run(compiler + [mode, "api.cpp", "api_consumer.cpp", "-o", "consumer"] + link,
                       cwd=root, check=True)
        subprocess.run(["./consumer"], cwd=root, check=True)
        if mode == "-UNDEBUG":
            for kind in ("scale", "opacity", "radius", "geometry"):
                failure = subprocess.run(["./consumer", kind], cwd=root, capture_output=True)
                if failure.returncode != 90:
                    sys.exit(f"Missing debug assertion for {kind}")

    for invalid in (
        "Canvas{}.pixel(0, 1, Color{0xffffff}, 0.5);",
        "Canvas{}.rect(1, 2, 3, 4, Color{0xffffff});",
        "Canvas{}.line(0, 0, 1, 1, Color{0xffffff}, 2);",
        "Canvas c; Sprite<1,1>{}.draw(c, 0, 0, ramp(Color{0xffffff}), 2);",
        "AdaptiveRate control;",
        "PixelEditor editor;",
        "Canvas c; Effects display{c};",
        'Canvas c; Widgets{c}.label(10, 20, "text");',
        'Canvas c; Widgets{c}.label(Point{}, "text", 2);',
        'Canvas c; Widgets{c}.meter(0, 0, 10, 100);',
        'Canvas c; Widgets{c}.toggle(0, 0, true);',
        'char data[8]{}; TextInput input{data,sizeof data}; auto copy=input;',
        'struct P : ListProvider { std::size_t size() const override {return 0;} std::string_view title(std::size_t) const override {return {};} }; ListView list{P{},Rect{}};',
        "KeyEvent bad{Key::enter, PointerAction::Down};",
        "Event bad = Key::left;",
        "layout::split(Rect{}, HorizontalAlign::Left, 3);",
        "Viewport::fit(Point{}, Size{});",
        "Sprite<1,1,1> legacy;",
        "Canvas c; c.blit(c,Point{},Rect{});",
        "Canvas c; c.blit(c.data(),Rect{},Point{});",
        "Theme removed;",
        "Palette removed;",
        "Shade removed{1};",
        "Paint removed{Color{}};",
        "Canvas{}.palette();",
        "Canvas{}.setPalette({});",
        "SpriteStyle bad{Scale{2}, Rotation::Deg90};",
        "SpriteView::fromRaw(nullptr, 0, Size{2,2}, 2);",
        "Sprite<1,1>{}.view();",
        'Canvas{}.text("A", 2, 3, 1, Color{0xffffff});',
        'Canvas{}.text("A", Point{}, Scale{2});',
        'TextStyle style; style.spacing = LineSpacing{1};',
        'TextStyle style; style.horizontal = VerticalAlign::Top;',
        "Canvas{}.pixel(Size{2,3});",
        "Canvas{}.pixel(Point{}, 0x123456);",
        "Canvas{}.rect(Rect{}, Opacity{1});",
        "Canvas{}.ellipse(Rect{}, Color{1}, Scale{2});",
        "Canvas{}.rect(Rect{}, Color{0xffffff}, Scale{1});",
        "Canvas{}.line(Point{}, Point{}, Color{0xffffff}, Opacity{1});",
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

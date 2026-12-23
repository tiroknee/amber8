"""Check RC1 fixtures independently of the C++ example decoder."""
from pathlib import Path
from tools.convert_sprite import expand

fixtures = Path("tests/fixtures/sprites")
colors = [bytes((i, 10+i, 20+i)) for i in range(8)]
for name, indices in (("mono", [0,7,7,0,0,7]), ("four", [0,2,5,7,5,2]), ("masked", [0,1,2,3,4,7])):
    source = (fixtures / (name + ".a8")).read_bytes()
    mask = b"\x3b" if name == "masked" else b""
    expected = b"A8\x02" + bytes([4 if mask else 0,3,0,2,0])
    expected += b"".join(colors[i] for i in indices) + mask
    assert expand(source, colors) == expected
    for bad in (source[:-1], source+b"x", expected, source[:3]+b"\x80"+source[4:]):
        try:
            expand(bad, colors)
        except ValueError:
            continue
        raise AssertionError("accepted invalid v1 input")

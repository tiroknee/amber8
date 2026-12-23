"""Expand one RC1 .a8 asset with an explicit eight-color ramp."""
import argparse
from pathlib import Path
import struct


def expand(source, colors):
    if len(source) < 8:
        raise ValueError("incomplete header")
    magic, version, flags, width, height = struct.unpack_from("<2sBBHH", source)
    bits = flags & 3
    if magic != b"A8" or version != 1 or not bits or flags & ~7 or not width or not height:
        raise ValueError("expected an RC1 v1 .a8 sprite")
    count = width * height
    end = 8 + (count * bits + 7) // 8
    if len(source) != end + ((count + 7) // 8 if flags & 4 else 0):
        raise ValueError("incorrect payload length")
    if len(colors) != 8 or any(len(c) != 3 for c in colors):
        raise ValueError("supply eight RRGGBB colors")
    maximum = (1 << bits) - 1
    out = bytearray(struct.pack("<2sBBHH", magic, 2, flags & 4, width, height))
    for i in range(count):
        offset, shift = divmod(i * bits, 8)
        word = source[8 + offset]
        if shift + bits > 8:
            word |= source[9 + offset] << 8
        index = (word >> shift) & maximum
        out.extend(colors[(index * 7 + maximum // 2) // maximum])
    out.extend(source[end:])
    return bytes(out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("colors", nargs=8, type=bytes.fromhex, metavar="RRGGBB")
    args = parser.parse_args()
    try:
        result = expand(args.source.read_bytes(), args.colors)
        with args.destination.open("xb") as output:
            output.write(result)
    except (ValueError, OSError) as error:
        parser.error(str(error))

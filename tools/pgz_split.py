#!/usr/bin/env python3
"""Split PGZ segments that start below $8000 and run past it.

The F256's program loader runs with its own code mapped at $8000 and upwards, so whatever
part of a segment that starts below $8000 lies above it is lost.  A segment that starts at
$8000 or above is loaded correctly.  So such a segment is cut in two at $8000.

With a program's gen_assets.h too: its icons become a segment of their own (ICONS_APART in src/plat_k2.c).
The Editor has a second program with it, the tutor's panel, which goes into two blocks at the top of the memory.
"""
import re
import sys

CUT = 0x8000
ICONS_AT = 0x1C000
TUTOR_AT = 0x7C000 - 0x8000       # seen at $8000 (programs/editor/tutor_main.c)


def split(data):
    if data[:1] != b"Z":
        raise ValueError("not a PGZ file (24-bit variant)")
    out, p = bytearray(b"Z"), 1
    while p < len(data):
        addr = int.from_bytes(data[p:p + 3], "little")
        size = int.from_bytes(data[p + 3:p + 6], "little")
        body = data[p + 6:p + 6 + size]
        p += 6 + size
        parts = [(addr, body)]
        if size and addr < CUT < addr + size:
            parts = [(addr, body[:CUT - addr]), (CUT, body[CUT - addr:])]
        for a, b in parts:
            out += a.to_bytes(3, "little") + len(b).to_bytes(3, "little") + b
    return bytes(out)


def main():
    if len(sys.argv) not in (3, 4, 5):
        sys.exit("usage: pgz_split.py in.pgz out.pgz [gen_assets.h [tutor.raw.pgz]]")
    with open(sys.argv[1], "rb") as fh:
        data = split(fh.read())
    if len(sys.argv) >= 4:
        text = open(sys.argv[3]).read()
        rows = re.search(r"gen_icons\[.*?= \{(.*?)\n\};", text, re.S).group(1)
        icons = bytes(int(n, 0) for n in re.findall(r"0x[0-9a-fA-F]+|\d+", rows))
        if not icons or len(icons) % 288 or len(icons) > 0x2000:
            sys.exit(f"{len(icons)} bytes of icons")
        data = b"Z" + ICONS_AT.to_bytes(3, "little") + len(icons).to_bytes(3, "little") + icons + data[1:]
    if len(sys.argv) == 5:
        with open(sys.argv[4], "rb") as fh:
            more = fh.read()
        p = 1
        while p < len(more):
            addr, size = int.from_bytes(more[p:p + 3], "little"), int.from_bytes(more[p + 3:p + 6], "little")
            body = more[p + 6:p + 6 + size]
            p += 6 + size
            if size:
                if not 0x8000 <= addr <= addr + size <= 0xC000:
                    sys.exit(f"the tutor has something at {addr:x}")
                data = b"Z" + (addr + TUTOR_AT).to_bytes(3, "little") + size.to_bytes(3, "little") + body + data[1:]
    with open(sys.argv[2], "wb") as fh:
        fh.write(data)
    print(f"{sys.argv[2]}: {len(data)} bytes")


if __name__ == "__main__":
    main()

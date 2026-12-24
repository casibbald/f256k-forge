#!/usr/bin/env python3
"""Turn .ppm pictures into .png beside them.  Only the standard library."""
import struct
import sys
import zlib
from pathlib import Path


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def main():
    out = Path(sys.argv[1])
    for name in sys.argv[2:]:
        data = Path(name).read_bytes()
        head, body = data.split(b"\n", 1)
        width, height = (int(n) for n in head.split()[1:3])
        rows = b"".join(b"\0" + body[y * width * 3:(y + 1) * width * 3] for y in range(height))
        (out / (Path(name).stem + ".png")).write_bytes(
            b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


if __name__ == "__main__":
    main()

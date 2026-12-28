#!/usr/bin/env python3
"""Makes NAME.pgz and NAME.big from a K2 program the K2's own loader cannot place.

    big_program.py PROGRAM.pgz FOLDER [NAME [HELP.txt]]

HELP.txt, at most 12 lines of 60, is on the screen while it loads.

See bigload/bigload.s. Needs ca65 and ld65 (cc65); CA65 and LD65 name others."""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent / 'bigload'
WINDOWS = (0x000000, 0x200000, 0x400000, 0x600000)      # of 512 KB each
WINDOW = 0x80000
TOP = 0xE000


def segments(data):
    """(address, bytes) of a .pgz, and where it starts."""
    width = {ord('Z'): 3, ord('z'): 4}.get(data[0])
    if not width:
        raise SystemExit('not a .pgz')
    at, found = 1, []
    while at < len(data):
        address = int.from_bytes(data[at:at + width], 'little')
        length = int.from_bytes(data[at + width:at + 2 * width], 'little')
        at += 2 * width
        if not length:
            return found, address
        if at + length > len(data):
            raise SystemExit('the file ends too early')
        found.append((address, data[at:at + length]))
        at += length
    raise SystemExit('it does not say where it starts')


def check(found, start):
    for a, b in found:
        end = a + len(b)
        window = a & ~0x1FFFFF
        if window not in WINDOWS or end > window + WINDOW:
            raise SystemExit(f'${a:06x}: outside the memory of a K2')
        if a < 0x200 or a < TOP and end > 0xC000 and a < 0x10000:
            raise SystemExit(f'${a:06x}: in the way of the K2 itself')
    if not 0x200 <= start < 0xC000:
        raise SystemExit('it starts at a strange place')


def gaps(found, lowest, highest):
    at = lowest
    for a, b in sorted((a, a + len(b)) for a, b in found):
        if b <= lowest:
            continue
        if a >= highest:
            break
        if a > at:
            yield at, a
        at = max(at, b)
    if at < highest:
        yield at, highest


def assemble(at, clears, all_memory, sectors=0, hole=0):
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        (folder / 'clears.inc').write_text(''.join(
            f'\t.byte ${a & 255:02x},${a >> 8 & 255:02x},${a >> 16:02x},${n & 255:02x},${n >> 8:02x}\n'
            for a, n in clears))
        (folder / 'link.cfg').write_text(
            f'MEMORY {{ LOW: start=${at:x}, size=$1800, file="low.bin"; ROOM: start=$0, size=0, file=""; }}\n'
            .replace(' ROOM: start=$0, size=0, file="";', '') +
            'SEGMENTS { CODE: load=LOW, type=rw; ROOM: load=LOW, type=bss, define=yes; }\n'
            f'SYMBOLS {{ __LOAD_AT__: type=export, value=${at:x}; }}\n')
        subprocess.run([os.environ.get('CA65', 'ca65'), '-D', f'NEEDS_ALL={int(all_memory)}',
                        '-D', f'DATA_SECTORS={sectors}', '-D', f'DATA_HOLE={hole}', '-I', str(folder), str(HERE / 'bigload.s'),
                        '-o', 'b.o'], check=True, cwd=folder)
        subprocess.run([os.environ.get('LD65', 'ld65'), '-C', 'link.cfg', 'b.o', '-o', 'b.bin',
                        '-m', 'b.map'], check=True, cwd=folder)
        code = (folder / 'low.bin').read_bytes()
        room = next(l.split() for l in (folder / 'b.map').read_text().splitlines()
                    if l.startswith('ROOM') and len(l.split()) == 5)
        return code, int(room[2], 16) + 1


def pack(data):
    """In the pieces bigload.s understands."""
    out, plain, seen, at, end = bytearray(), 0, {}, 0, len(data)

    def as_they_are(upto):
        for a in range(plain, upto, 127):
            piece = data[a:min(a + 127, upto)]
            out.append(len(piece))
            out.extend(piece)

    while at < end:
        best = far = 0
        key = data[at:at + 4]
        if len(key) == 4:
            for old in seen.get(key, ()):
                n = 4
                while n < 131 and at + n < end and data[old + n] == data[at + n]:
                    n += 1
                if n > best:
                    best, far = n, at - old
                    if n == 131:
                        break
        if best > 4:
            as_they_are(at)
            out.append(128 + best - 4)
            out.extend(far.to_bytes(2, 'little'))
            for a in range(at, min(at + best, end - 3), 1 if best < 24 else 8):
                seen[data[a:a + 4]] = (a, *seen.get(data[a:a + 4], ())[:7])
            at += best
            plain = at
        else:
            if len(key) == 4:
                seen[key] = (at, *seen.get(key, ())[:7])
            at += 1
    as_they_are(end)
    out.append(0)
    return bytes(out)


def unpack(data):
    out, at = bytearray(), 0
    while data[at]:
        n = data[at]
        at += 1
        if n < 128:
            out += data[at:at + n]
            at += n
        else:
            far = data[at] | data[at + 1] << 8
            at += 2
            for _ in range(n - 124):
                out.append(out[-far])
    return bytes(out)


def make(data, words='', sectors=0, hole=0, all_memory=False):
    """The two files. A program that reads a card of its own by sectors can have a file for it:
    so many `sectors`, the first one's number to be left in the 4 bytes at `hole`."""
    found, start = segments(data)
    found = [(a, b) for a, b in found if b]
    check(found, start)
    windows = WINDOWS if all_memory or any(a >= WINDOWS[1] for a, b in found) else WINDOWS[:1]
    low = [(a, b) for a, b in found if a < 0xC000]
    # the loader: in the first gap of bank zero that takes it
    size = assemble(0x200, [(0, 0)] * 34, len(windows) > 1, sectors, 0x200000)
    size = size[1] - 0x200
    for a, b in gaps(low, 0x200, 0xC000):
        if b - a >= size:
            at = a
            break
    else:
        raise SystemExit(f'no place for the loader ({size} bytes) in bank zero')
    # the top 8 KB waits in a gap somewhere above
    for window in windows:
        place = next((a for a, b in gaps(found, max(window, 0x10000), window + WINDOW)
                      for a in [a if (a & 0xFFFF) + 0x2000 <= 0x10000 else (a + 0xFFFF) & ~0xFFFF]
                      if b - a >= 0x2000), None)
        if place is not None:
            stage = place
            break
    else:
        raise SystemExit('no place for the top 8 KB to wait')
    top = bytearray(0x2000)
    for a, b in found:
        if TOP <= a < 0x10000:
            top[a - TOP:a - TOP + len(b)] = b
    blocks = [(a, b) for a, b in found if not TOP <= a < 0x10000]
    if any(top):
        blocks.append((stage, bytes(top)))
    out = bytearray()
    for a, b in blocks:
        while b:
            n = min(len(b), 0x10000 - (a & 0xFFFF))
            packed = pack(b[:n])
            if unpack(packed) != b[:n]:
                raise SystemExit('packing went wrong')
            out += a.to_bytes(3, 'little') + packed
            a, b = a + n, b[n:]
    out += bytes((0, 0, 0x80))
    lines = words.strip('\n').split('\n')
    if len(lines) > 12 or any(len(l) > 60 for l in lines):
        raise SystemExit('too many words to help')
    out[:0] = words.strip('\n').encode('ascii') + b'\0'
    whole = 11 + len(out)
    head = b'BIG1' + start.to_bytes(2, 'little') + stage.to_bytes(3, 'little')
    big = head + (whole // 256).to_bytes(2, 'little') + bytes(out)

    clears = [(0x200, at - 0x200 - 2)] if at > 0x202 else []
    clears.append((at + size, 0xC000 - at - size - 2))
    for window in windows:
        clears += [(window + bank * 0x10000, 0xFFFE) for bank in range(8) if window or bank]
    if TOP <= hole < 0x10000:
        hole += stage - TOP
    code, end = assemble(at, clears, len(windows) > 1, sectors, hole)
    if end > at + size:
        raise SystemExit('the loader grew')
    pgz = b'Z' + at.to_bytes(3, 'little') + len(code).to_bytes(3, 'little') + code
    pgz += at.to_bytes(3, 'little') + bytes(3)
    return pgz, big, at, stage


def main():
    source, folder = Path(sys.argv[1]), Path(sys.argv[2])
    name = sys.argv[3] if len(sys.argv) > 3 else source.stem
    words = Path(sys.argv[4]).read_text() if len(sys.argv) > 4 else ''
    pgz, big, at, stage = make(source.read_bytes(), words)
    folder.mkdir(parents=True, exist_ok=True)
    (folder / f'{name}.pgz').write_bytes(pgz)
    (folder / f'{name}.big').write_bytes(big)
    print(f'{name}: loader at ${at:04x} ({len(pgz)} bytes), top waits at ${stage:06x}, {len(big):,} bytes')


if __name__ == '__main__':
    main()

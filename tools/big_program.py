#!/usr/bin/env python3
"""Makes NAME.pgz and NAME.big from a K2 program that wants the K2 to itself.

    big_program.py PROGRAM.pgz FOLDER [NAME [HELP.txt]]

HELP.txt, at most 12 lines of 60, is on the screen while it loads.

See bigload/bigload.s. Needs ca65 and ld65 (cc65); CA65 and LD65 name others."""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent / 'bigload'
MEMORY = 0x80000                # the core a K2 comes with has 512 KB
LOADER_BELOW = 0x8000           # what is above, the loader uses to look at the rest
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
        if a + len(b) > MEMORY:
            raise SystemExit(f'${a:06x}: more than the 512 KB of a K2')
        if a < 0x200 or a < TOP and a + len(b) > 0xC000 and a < 0x10000:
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


def assemble(at, clears, sectors=0, hole=0):
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        (folder / 'clears.inc').write_text(''.join(
            f'\t.byte ${a & 255:02x},${a >> 8:02x},${n & 255:02x},${n >> 8:02x}\n'
            for a, n in clears))
        (folder / 'link.cfg').write_text(
            f'MEMORY {{ LOW: start=${at:x}, size=$1800, file="low.bin"; ROOM: start=$0, size=0, file=""; }}\n'
            .replace(' ROOM: start=$0, size=0, file="";', '') +
            'SEGMENTS { CODE: load=LOW, type=rw; ROOM: load=LOW, type=bss, define=yes; }\n'
            f'SYMBOLS {{ __LOAD_AT__: type=export, value=${at:x}; }}\n')
        subprocess.run([os.environ.get('CA65', 'ca65'), '-D', f'DATA_SECTORS={sectors}', '-D', f'DATA_HOLE={hole}', '-I', str(folder), str(HERE / 'bigload.s'),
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


def way_out(data, at):
    """The program with RUN STOP to leave it: bigload/wayout.s at `at`, where nothing of the program is."""
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        (folder / 'link.cfg').write_text(f'MEMORY {{ LOW: start=${at:x}, size=$140, file="out.bin"; }}\n'
                                         'SEGMENTS { CODE: load=LOW, type=rw; }\n')
        subprocess.run([os.environ.get('CA65', 'ca65'), str(HERE / 'wayout.s'), '-o', 'o.o'], check=True, cwd=folder)
        subprocess.run([os.environ.get('LD65', 'ld65'), '-C', 'link.cfg', 'o.o'], check=True, cwd=folder)
        code = (folder / 'out.bin').read_bytes()
    found, start = segments(data)
    for a, b in found:
        if a < at + len(code) and at < a + len(b):
            raise SystemExit('the way out is in the way')

    def call(number, before, after):
        nonlocal data
        old = before + after
        if data.count(old) != 1:
            raise SystemExit(f'it does not read the keys as we know it: {old.hex()} {data.count(old)}')
        data = data.replace(old, b'\x20' + (at + 3 * number).to_bytes(2, 'little') + after)

    call(0, b'\xad\xc1\xdd', b'\x4a')                         # lda $ddc1 / lsr
    first = data.index(b'\xad\xc0\xdd')
    second = data.index(b'\xad\xc0\xdd', first + 3)
    if second - first > 6 or data.count(b'\xad\xc0\xdd') != 2:
        raise SystemExit('it does not read the optical keyboard as we know it')
    call(1, b'\xad\xc0\xdd', data[first + 3:second])
    call(2, b'\xad\xc0\xdd', b'')
    call(3, b'\xad\x00\xdb', b'')
    call(4, b'\xad\x42\xd6', b'')
    end = 7 if data[0] == ord('z') else 6
    if data[0] != ord('Z'):
        raise SystemExit('only for the 24-bit .pgz')
    return data[:-end] + at.to_bytes(3, 'little') + len(code).to_bytes(3, 'little') + code + data[-end:]


def make(data, words='', sectors=0, hole=0):
    """The two files. A program that reads a card of its own by sectors can have a file for it:
    so many `sectors`, the first one's number to be left in the 4 bytes at `hole`."""
    found, start = segments(data)
    found = [(a, b) for a, b in found if b]
    check(found, start)
    low = [(a, b) for a, b in found if a < 0xC000]
    # the loader: in the first gap of bank zero that takes it
    size = assemble(0x200, [(0, 0)] * 2, sectors, 0x200)
    size = size[1] - 0x200
    for a, b in gaps(low, 0x200, LOADER_BELOW):
        if b - a >= size:
            at = a
            break
    else:
        raise SystemExit(f'no place for the loader ({size} bytes) in bank zero')
    # the top 8 KB waits in a block of its own above
    used = {n for a, b in found for n in range(a >> 13, (a + len(b) - 1 >> 13) + 1)}
    free = [n for n in range(8, MEMORY >> 13) if n not in used]
    if not free:
        raise SystemExit('no place for the top 8 KB to wait')
    stage = free[0] << 13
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

    clears = [(a, n) for a, n in ((0x200, at - 0x200), (at + size, 0xC000 - at - size)) if n]
    if TOP <= hole < 0x10000:
        hole += stage - TOP
    code, end = assemble(at, clears, sectors, hole)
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

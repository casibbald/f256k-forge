"""What the rebuilt games share: the old program's parts, the compiler, and the way back to Forge."""
import json
import os
import runpy
import subprocess
from pathlib import Path

SHARED = Path(__file__).resolve().parent
def parts(path):
    data, at, found = Path(path).read_bytes(), 1, {}
    while at < len(data):
        where, size = (int.from_bytes(data[at + i:at + i + 3], 'little') for i in (0, 3))
        at += 6
        if size:
            found[where] = data[at:at + size]
        at += size
    return found


def segment(where, body=b''):
    return where.to_bytes(3, 'little') + len(body).to_bytes(3, 'little') + bytes(body)


class Source:
    def __init__(self, path):
        self.text = Path(path).read_text()

    def swap(self, old, new, times=1):
        if self.text.count(old) != times:
            raise SystemExit(f'not the source this was made for: {self.text.count(old)} of {old[:60]!r}')
        self.text = self.text.replace(old, new)

    def cut(self, first, last, new):
        i = self.text.index(first)
        j = self.text.index(last, i)
        self.text = self.text[:i] + new + self.text[j:]

    def include(self, name, path):
        self.swap(f'#include "{name}"', Path(path).read_text())


def program(text, name, work, cc8b, following=0):
    """The compiled game as (.pgz without its last segment, `run`, `cold`, end, the compiler's layout).
    `following`: what comes after the cold start, when that is not the game itself (see start.s)."""
    cc8b, work = Path(cc8b).resolve(), Path(work).resolve()
    work.mkdir(parents=True, exist_ok=True)
    (work / f'{name}.c').write_text(text)
    env = dict(os.environ)
    if env.get('CA65'):
        env['PATH'] = str(Path(env['CA65']).parent) + ':' + env['PATH']
        os.environ['PATH'] = env['PATH']
    subprocess.run([str(cc8b / 'compiler/target/release/cc8b'), '--target', '65816', '--whole-program', '--link', '-O1',
                    '--entry', 'k2_game', f'{name}.c', '-o', f'{name}.bin'], check=True, cwd=work, env=env)
    made = runpy.run_path(str(cc8b / 'tools/k2/pack.py'))['pack'](work / f'{name}.bin', 'k2_game').read_bytes()
    layout = json.loads((work / f'{name}.json').read_text())
    boot, end = int.from_bytes(made[-6:-3], 'little'), len(made) - 6
    assert made[end - 6:end - 3] == b'\x18\xfb\x20' and made[end - 1] == 0xdb
    entry = int.from_bytes(made[end - 3:end - 1], 'little')
    pages = layout['ram_bytes'] + 255 & ~255
    (work / 'start.cfg').write_text(f'MEMORY {{ M: start=${boot:x}, size=$200, file="start.bin"; }}\n'
                                    'SEGMENTS { CODE: load=M, type=rw; }\n')
    subprocess.run(['ca65', '-D', f'ENTRY={entry}', '-D', f'NEXT={following}', '-D', f'VARIABLES={layout["ram_origin"]}',
                    '-D', f'VARIABLES_SIZE={pages}', '-g', str(SHARED / 'start.s'), '-o', 'start.o'], check=True, cwd=work, env=env)
    subprocess.run(['ld65', '-C', 'start.cfg', 'start.o', '-Ln', 'start.lbl'], check=True, cwd=work, env=env)
    start = (work / 'start.bin').read_bytes()
    cold = next(int(l.split()[1], 16) for l in (work / 'start.lbl').read_text().splitlines() if l.endswith(' .cold'))
    head, at = made[:end], 1
    while True:                                 # the last segment grows: its length stands before it
        size = int.from_bytes(head[at + 3:at + 6], 'little')
        if at + 6 + size == len(head):
            break
        at += 6 + size
    head = head[:at + 3] + (size - 6 + len(start)).to_bytes(3, 'little') + head[at + 6:-6] + start
    return head, boot, cold, boot + len(start), layout

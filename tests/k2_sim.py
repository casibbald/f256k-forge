"""Run a program for the K2, the very file that goes on the card, on a simulated 6502 with the K2's screen, sprites
and kernel, press keys, and compare the screen after each with what the same program shows on this computer.
This finds what the tests on this computer cannot: code that oscar64 has made wrong.

usage: k2_sim.py program.pgz program_prog_test "steps" [/path=file ...]
steps: letters are keys; <+right> <-right> press and let go; <space> <up> <down> <left> <right> <enter> <stop> <bs>; <N> = N ticks of the program's clock
a file, or all of a folder, is put on the pretend card, and those of a child (under 240 bytes) are compared at the end; the program's own test must have the same ones in its "script" mode
"""
import pathlib
import random
import re
import subprocess
import sys
import tempfile

from py65.devices.mpu65c02 import MPU

sys.path.insert(0, str(pathlib.Path(__file__).parent.parent / "tools"))
from make_cart import segments  # noqa: E402

NAMED = {"up": 16, "down": 14, "left": 2, "tab": 9, "right": 6, "enter": 13, "stop": 3, "bs": 8, "space": 32, "home": 1, "end": 5, "del": 127}
FRAMES_A_TICK, FIRST_FRAME = 4, 21
SPRITES = 0x1900                # $D900 in page 0

# The kernel's answers (f_api.h): an event's number is twice its place in "struct events"
KEY = 8
RELEASED = 10
F_NOT_FOUND, F_OPENED, F_DATA, F_WROTE, F_EOF, F_CLOSED, F_DELETED, F_ERROR = 40, 42, 44, 46, 48, 50, 54, 56
F_RENAMED = 52
D_OPENED, D_VOLUME, D_FILE, D_FREE, D_EOF, D_CLOSED, D_ERROR, D_CREATED = 60, 62, 64, 66, 68, 70, 72, 74


class Left(Exception):
    """The program has started the K2 again, and so Forge."""


class Memory:
    def __init__(self):
        self.ram, self.map, self.ctrl, self.io = bytearray(0x80000), list(range(8)), 0x33, 0
        random.Random(5).shuffle(noise := bytearray(range(256)) * 64)
        for at in range(0x200, 0x80000 - len(noise), len(noise)):       # what was there before is anything
            self.ram[at:at + len(noise)] = noise
        self.pages = [bytearray(0x2000) for _ in range(4)]

    def __getitem__(self, at):
        if 16 <= at < 0xA000 or at >= 0xE000 or at < 0xC000 and at >= 0xA000:
            return self.ram[self.map[at >> 13] << 13 | at & 0x1FFF]
        if at >= 0xC000:
            return self.ram[self.map[6] << 13 | at & 0x1FFF] if self.io & 4 else self.pages[self.io & 3][at & 0x1FFF]
        if at < 2:
            return self.io if at else self.ctrl
        return self.map[at - 8] if at >= 8 and self.ctrl & 0x80 else self.ram[at]

    def __setitem__(self, at, value):
        if 0xC000 <= at < 0xE000 and not self.io & 4:
            page = self.pages[self.io & 3]
            page[at & 0x1FFF] = value
            if 0xDE00 <= at < 0xDE04 and self.io & 3 == 0:          # the K2 multiplies in hardware
                product = (page[0x1E00] | page[0x1E01] << 8) * (page[0x1E02] | page[0x1E03] << 8)
                page[0x1E10:0x1E14] = product.to_bytes(4, "little")
        elif at == 0:
            self.ctrl = value
        elif at == 1:
            self.io = value
        elif 8 <= at < 16 and self.ctrl & 0x80:
            if value == 0x7F:
                raise Left
            self.map[at - 8] = value
        else:
            assert at < 0xE000, f"written over the kernel, at ${at:04x}"
            self.ram[self.map[at >> 13] << 13 | at & 0x1FFF] = value

    def word(self, at):
        return self[at] | self[at + 1] << 8


class Kernel:
    """Each question gets its answer at once, as an event."""

    def __init__(self, memory, files):
        self.m, self.files, self.events, self.frames = memory, files, [], FIRST_FRAME
        self.data = self.ext = b""
        self.streams = {}

    def text(self):
        at = self.m.word(0xFB)
        return "/" + bytes(self.m[at + i] for i in range(self.m[0xFD])).decode("ascii")

    def find(self, path):
        return next((p for p in self.files if p.lower() == path.lower()), None)

    def put(self, at, data, room):
        for i, b in enumerate(data[:room or 256]):
            self.m[at + i] = b

    def answer(self, kind, *rest, data=b"", ext=b""):
        self.events.append((bytes([kind, 0, 0, 1, 0, *rest]), data, ext))

    def call(self, number):         # the accumulator, or None: it failed
        m = self.m
        if number == 0:                                 # NextEvent
            if not self.events:
                return None
            event, self.data, self.ext = self.events.pop(0)
            self.put(m.word(0xF0), event, 0)
        elif number == 1:                               # ReadData
            self.put(m.word(0xFB), self.data, m[0xFD])
        elif number == 2:                               # ReadExt
            self.put(m.word(0xFB), self.ext, m[0xFD])
        elif number == 23:                              # File.Open
            path = self.text()
            if m[0xF5] == 1:
                self.files[self.find(path) or path] = b""
            path = self.find(path)
            self.streams["file"] = [path, 0]
            self.answer(F_NOT_FOUND if path is None else F_OPENED)
        elif number == 24:                              # File.Read: less than was asked for, as it may be
            path, at = self.streams["file"]
            part = self.files[path][at:at + min(m[0xF4], 200)]
            self.streams["file"][1] += len(part)
            self.answer(F_DATA if part else F_EOF, m[0xF4], len(part), data=part)
        elif number == 25:                              # File.Write
            at = m.word(0xFB)
            self.files[self.streams["file"][0]] += bytes(m[at + i] for i in range(m[0xFD]))
            self.answer(F_WROTE, m[0xFD], m[0xFD])
        elif number == 26:
            self.answer(F_CLOSED)
        elif number == 27:                              # File.Rename
            path, at = self.find(self.text()), m.word(0xF8)
            to = "/" + bytes(m[at + i] for i in range(m[0xFA])).decode("ascii")
            if path is None or self.find(to):
                self.answer(F_ERROR)
            else:
                self.files[to] = self.files.pop(path)
                self.answer(F_RENAMED)
        elif number == 28:
            path = self.find(self.text())
            self.files.pop(path, None)
            self.answer(F_DELETED if path else F_NOT_FOUND)
        elif number == 30:                              # Directory.Open
            path = self.text().rstrip("/").lower() + "/"
            inside = {}
            for p in self.files:
                if p.lower().startswith(path):
                    name, _, more = p[len(path):].partition("/")
                    inside[name] = 0 if more else max(1, len(self.files[p]) // 512)
            self.streams["dir"] = [(D_VOLUME, "K2TEST", 0)] + [(D_FILE, n, s) for n, s in inside.items()] + [(D_FREE, "", 5000)]
            self.answer(D_OPENED if inside else D_ERROR)
        elif number == 31:
            if not self.streams["dir"]:
                self.answer(D_EOF)
            else:
                kind, name, size = self.streams["dir"].pop(0)
                self.answer(kind, len(name), 0, data=name.encode(), ext=size.to_bytes(4, "little"))
        elif number == 32:
            self.answer(D_CLOSED)
        elif number == 33:
            self.answer(D_CREATED)
        elif number == 60:                              # Clock.SetTimer, asked what time it is
            assert m[0xF3] & 0x80, "only the time is pretended"
            return 0 if m[0xF3] & 1 else self.frames & 255
        elif number == 55:                              # Clock.GetTime: the library asks, the programs do not
            self.put(m.word(0xFB), bytes(8), m[0xFD])
        elif number != 3:
            raise AssertionError(f"kernel call {number} is not pretended")
        return 1


class K2:
    def __init__(self, pgz, files):
        self.m = Memory()
        self.kernel = Kernel(self.m, files)
        start = None
        for at, body in segments(pgz):
            self.m.ram[at:at + len(body)] = body
            if not body:
                start = at
        self.cpu = MPU(memory=self.m, pc=start)
        self.cpu.sp = 0xF0

    def settle(self, limit=100_000_000):
        """Until it has nothing left to do."""
        cpu, kernel, step = self.cpu, self.kernel, self.cpu.step
        for _ in range(limit):
            pc = cpu.pc
            if pc >= 0xFF00:
                number = (pc - 0xFF00) >> 2
                a = kernel.call(number)
                if a is None:
                    cpu.p |= 1
                else:
                    cpu.a, cpu.p = a, cpu.p & 0xFE
                cpu.pc = ((self.m[0x100 + (cpu.sp + 1 & 255)] | self.m[0x100 + (cpu.sp + 2 & 255)] << 8) + 1) & 0xFFFF
                cpu.sp = cpu.sp + 2 & 255
                if number == 3 and not kernel.events:
                    return
                continue
            step()
        sys.exit(f"still busy at ${cpu.pc:04x}")

    def screen(self):
        chars, colours = self.m.pages[2], self.m.pages[3]
        sprites = []
        for i in range(48):
            s = self.m.pages[0][SPRITES + i * 8:SPRITES + i * 8 + 8]
            if s[0] & 1:
                address, x, y = int.from_bytes(s[1:4], "little"), s[4] | s[5] << 8, s[6] | s[7] << 8
                sprites.append(f"{i} {(address - 0x10000) >> 10} {x - 28} {y - 28}")
        io = self.m.pages[0]
        if io[0x1000] & 4:                              # a program's screen
            assert io[0x100D:0x1010] == bytes(3) and io[0x1000] & 16, "the chip's background is not black: some televisions show nothing"
            tiles = int.from_bytes(io[0x1280:0x1283], "little")
            assert io[0x1003] == 6 and io[0x1218] == 0x11 and int.from_bytes(io[0x1219:0x121C], "little") == 0x1F000, "there is no ground"
            assert bytes(self.m.ram[0x1F000:0x1F000 + 42 * 64]) == bytes([32, 0]) * 42 * 32, "the ground's map is spoilt"
            assert bytes(self.m.ram[tiles + 32 * 64:tiles + 33 * 64]) == b"\1" * 64, "the ground's tile is spoilt"
        page = bytes(self.m.ram[0x20000:0x20000 + 320 * 240]) if self.m.pages[0][0x1000] & 8 else b""
        if self.m.pages[0][0x1200] & 1:                 # the sheet: a tile map, letters and their looks (kit/sheet_k2.c)
            tiles = b"".join(bytes(self.m.ram[at + 2:at + 82]) for at in range(0x14000, 0x14000 + 30 * 84, 84))   # 42 in a row; the first is not shown
            page += bytes(tiles[::2]) + bytes(b & 7 | (8 if b >> 3 == 3 else 0) for b in tiles[1::2])
        return bytes(chars[:4800]), bytes(colours[:4800]), sprites, page

    def shapes(self, row):
        """What stands in a row, as dots: letters in the bars are made of halves (src/plat_k2.c)."""
        font = self.m.pages[1][0x800:0x1000]
        return [bytes(font[c * 8:c * 8 + 8]) for c in self.m.pages[2][row * 80:row * 80 + 80]]


FONT = bytes(int(n) for n in re.findall(r"\d+", re.search(r"gen_font\[2048\] = \{(.*?)\};", pathlib.Path("src/gen_assets.h").read_text(), re.S)[1]))
BAR, HINTS = 1, 58


def wanted_row(chars, colours, y):
    """The shapes and colours of a row, from the screen of this computer, where the bars' letters are not moved."""
    bar = {BAR - 1: BAR, BAR: BAR, HINTS: HINTS, HINTS + 1: HINTS}.get(y, y)
    colours = colours[bar * 80:bar * 80 + 80]
    shapes = [FONT[c * 8:c * 8 + 8] for c in chars[bar * 80:bar * 80 + 80]]
    if y in (BAR - 1, HINTS):
        lined = [y == HINTS and c & 15 in (2, 7) for c in colours]
        shapes = [(b"\xff" if line else b"\0") + bytes(4) + s[:3] for s, line in zip(shapes, lined)]
    elif y in (BAR, HINTS + 1):
        shapes = [s[3:] + bytes(3) for s in shapes]
    return shapes, colours


def steps_of(text):
    """CTRL and SHIFT keys are what programs/kit/kit.h makes of them."""
    for one in re.findall(r"<[csf]-?\w+>|<[+-]?\w+>|.", text):
        m = re.fullmatch(r"<([csf])-?(\w+)>", one)
        if m and m[1] == "c" and "-" in one and len(m[2]) == 1:
            yield "key", 0x80 + (ord(m[2]) & 31)
        elif m and "-" in one and m[2] in NAMED:
            yield "key", (0xD0 if m[1] == "c" else 0xA0) + NAMED[m[2]]
        elif m and m[1] == "f" and m[2].isdigit():
            yield "key", 0xC0 + int(m[2])
        else:
            yield from simple_steps(one)


def simple_steps(text):
    for hold, name, key in re.findall(r"<([+-]?)(\w+)>|(.)", text):
        if hold:
            yield "down" if hold == "+" else "up", NAMED[name]
            continue
        yield ("tick", int(name)) if name.isdigit() else ("key", NAMED[name] if name else ord(key))


def shown(row):
    return "".join(chr(b) if 32 <= b < 127 else "~" for b in row)


def main():
    pgz, test, text = sys.argv[1:4]
    files, small = {}, []
    for pair in sys.argv[4:]:
        if pair == "--show":                            # the K2's last screen
            continue
        path, ours = pair.split("=", 1)
        if pathlib.Path(ours).is_dir():                 # all that is in it
            files.update({path + "/" + str(p.relative_to(ours)): p.read_bytes() for p in sorted(pathlib.Path(ours).rglob("*")) if p.is_file()})
            continue
        files[path] = pathlib.Path(ours).read_bytes()
        if len(files[path]) < 240:
            small += [path, ours]
    steps = list(steps_of(text))
    with tempfile.TemporaryDirectory() as folder:
        script, out = pathlib.Path(folder) / "script", pathlib.Path(folder) / "out"
        script.write_text("".join(f"{dict(tick='t', key='k', down='d', up='u')[kind]} {n}\n" for kind, n in steps))
        subprocess.run([test, "script", str(script), str(out), *small], check=True, stdout=subprocess.DEVNULL)
        want = out.read_bytes().split(b"\n--\n")[:-1]
    assert len(want) == len(steps) + 1 + len(small) // 2, "the test on this computer stopped early"
    k2 = K2(pathlib.Path(pgz).read_bytes(), files)
    k2.settle()
    longest = 0
    for n in range(len(steps) + 1):
        if n and n == len(steps) and steps[-1] == ("key", NAMED["stop"]) and k2.m.ctrl == 0xB3:
            break                                       # left: the screen is Forge's again
        done = "at the start" if not n else f"after step {n}, {steps[n - 1]}"
        chars, colours, sprites, page = k2.screen()
        w_chars, w_colours, w_sprites = want[n][:4800], want[n][4800:9600], want[n][9600:]
        w_sprites, _, w_page = w_sprites.partition(b"page\n")
        if b"sheet\n" in w_sprites:
            w_sprites, _, w_page = w_sprites.partition(b"sheet\n")
        w_sprites = w_sprites.decode().split("\n")
        if "--show" in sys.argv and n == len(steps):
            print("\n".join(shown(chars[y * 80:y * 80 + 80]) for y in range(60) if chars[y * 80:y * 80 + 80].strip()))
        for y in range(60):
            a, b = y * 80, y * 80 + 80
            if (k2.shapes(y), colours[a:b]) != wanted_row(w_chars, w_colours, y):
                sys.exit(f"{pgz}: {done}, row {y} is not what it should be\n  K2:     {shown(chars[a:b])}\n  wanted: {shown(w_chars[a:b])}\n"
                         f"  colours {colours[a:b].hex()}\n  wanted  {w_colours[a:b].hex()}")
        if sprites != [s for s in w_sprites if s]:
            sys.exit(f"{pgz}: {done}, the pictures are {sprites}, not {w_sprites}")
        if page != w_page and len(w_page) == 2400:
            at = next(i for i in range(2400) if page[i:i + 1] != w_page[i:i + 1])
            row = at % 1200 // 40 * 40 + at // 1200 * 1200
            sys.exit(f"{pgz}: {done}, the sheet differs at {at % 40}, {at % 1200 // 40}{' in looks' if at >= 1200 else ''}\n  K2:     "
                     f"{shown(page[row:row + 40]) if at < 1200 else page[row:row + 40].hex()}\n"
                     f"  wanted: {shown(w_page[row:row + 40]) if at < 1200 else w_page[row:row + 40].hex()}")
        if page != w_page:
            at = next((i for i in range(len(w_page)) if page[i:i + 1] != w_page[i:i + 1]), 0)
            many = [i for i in range(len(w_page)) if page[i] != w_page[i]] if len(page) == len(w_page) else []
            sys.exit(f"{pgz}: {done}, the page differs first at {at % 320}, {at // 320}, in {len(many)} dots, up to row"
                     f" {many[-1] // 320 if many else '?'}: {page[at:at + 16].hex()}, not {w_page[at:at + 16].hex()}")
        if n < len(steps):
            kind, value = steps[n]
            began = k2.cpu.processorCycles
            if kind != "tick":
                raw, mod = value, None
                if value == 127:
                    raw = 0x91
                elif 0x80 < value < 0x9B:                       # CTRL and a letter
                    raw, mod = value - 0x80 + 96, 2
                elif 0xA0 < value < 0xB8:                       # SHIFT and an arrow
                    raw, mod = value - 0xA0, 0
                elif 0xC0 < value < 0xC9:
                    raw = value - 0xC0 + 0x80
                elif value > 0xD0:                              # CTRL and an arrow
                    raw, mod = value - 0xD0, 2
                put = k2.kernel.events.append
                if mod is not None:
                    put((bytes([KEY, 0, 0, 0, mod, 0, 0x80]), b"", b""))
                if kind != "up":
                    put((bytes([KEY, 0, 0, 0, raw, raw & 0x7F if value < 0x100 else 0, 0]), b"", b""))
                if kind != "down":
                    put((bytes([RELEASED, 0, 0, 0, raw, raw & 0x7F, 0]), b"", b""))
                if mod is not None:
                    put((bytes([RELEASED, 0, 0, 0, mod, 0, 0x80]), b"", b""))
                try:
                    k2.settle()
                except Left:
                    assert n == len(steps) - 1, f"it left {done}"
            else:
                for _ in range(value):
                    k2.kernel.frames += FRAMES_A_TICK
                    k2.settle()
            longest = max(longest, k2.cpu.processorCycles - began)
    for path, text in zip(small[::2], want[len(steps) + 1:]):
        if files[path] != text:
            sys.exit(f"{pgz}: {path} is {files[path]}, not {text}")
    print(f"{pathlib.Path(pgz).name}: {len(steps)} steps, the K2's screen is right after each; the longest took {longest / 6_290_000:.1f} s")


if __name__ == "__main__":
    main()

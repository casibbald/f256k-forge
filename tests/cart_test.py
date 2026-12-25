"""Run the installer, then the cartridge it wrote, on a simulated 6502 with the K2's memory map
and flash chip.  The program must end up in memory just as the card's loader would leave it.

usage: cart_test.py forge.pgz cartridge-now.pgz
"""
import pathlib
import sys

from py65.devices.mpu65c02 import MPU

sys.path.insert(0, str(pathlib.Path(__file__).parent.parent / "tools"))
from make_cart import segments  # noqa: E402

CART = 0x100000


class Flash:
    """The SST39VF020's commands: name itself, erase 4 KB, write a byte (only from 1 to 0)."""

    def __init__(self, lines=0x3FFFF):                  # the address lines that work
        self.data, self.lines = bytearray(b"\xa5" * 0x40000), lines        # not blank: erasing must work
        self.seen, self.naming = [], False

    def read(self, at):
        at &= self.lines
        if self.naming:
            return {0: 0xBF, 1: 0xD6}.get(at, 0)
        return self.data[at]

    def write(self, at, value):
        at &= self.lines
        if self.seen == ["a0"]:
            self.data[at] &= value
            self.seen = []
            return
        self.seen.append((at & 0x7FFF, value))
        s = self.seen
        unlock = [(0x5555, 0xAA), (0x2AAA, 0x55)]
        if s == unlock[:len(s)]:
            return
        if s[:2] == unlock and len(s) >= 3 and s[2][0] == 0x5555:
            what, rest = s[2][1], s[3:]
            if what == 0x90:
                self.naming, self.seen = True, []
            elif what == 0xF0:
                self.naming, self.seen = False, []
            elif what == 0xA0:
                self.seen = ["a0"]
            elif what == 0x80 and rest == unlock[:len(rest)]:
                return
            elif what == 0x80 and rest[:2] == unlock and rest[2][1] == 0x30:
                start = at & ~0xFFF
                self.data[start:start + 0x1000] = b"\xff" * 0x1000
                self.seen = []
            else:
                raise AssertionError(f"unknown command {s}")
            return
        raise AssertionError(f"a stray write to the cartridge: {s}")


class Machine:
    """What the 6502 sees: $00/$01, the map at $08-$0F while it is open, eight 8 KB windows."""

    def __init__(self, flash):
        self.ram, self.flash = bytearray(0x80000), flash
        self.map, self.ctrl, self.io = list(range(8)), 0x33, 0
        self.text = bytearray(b" " * 0x2000)

    def where(self, at):
        return self.map[at >> 13] * 0x2000 + (at & 0x1FFF)

    def __getitem__(self, at):
        if isinstance(at, slice):
            return [self[i] for i in range(*at.indices(65536))]
        if at == 0:
            return self.ctrl
        if at == 1:
            return self.io
        if 8 <= at < 16 and self.ctrl & 0x80:
            return self.map[at - 8]
        if 0xC000 <= at < 0xE000:
            return self.text[at - 0xC000] if self.io == 2 else 0
        real = self.where(at)
        return self.flash.read(real - CART) if real >= CART else self.ram[real]

    def __setitem__(self, at, value):
        if at == 0:
            self.ctrl = value
        elif at == 1:
            self.io = value
        elif 8 <= at < 16 and self.ctrl & 0x80:
            assert self.ctrl & 0x33 == 0x33, "changing a map that is not this program's"
            self.map[at - 8] = value
        elif 0xC000 <= at < 0xE000:
            if self.io == 2:
                self.text[at - 0xC000] = value
        elif self.where(at) >= CART:
            self.flash.write(self.where(at) - CART, value)
        else:
            self.ram[self.where(at)] = value

    def line(self, row):
        return self.text[row * 80 + 8:row * 80 + 80].decode("ascii").strip()


def load(machine, pgz):
    start = None
    for at, body in segments(pgz):
        machine.ram[at:at + len(body)] = body
        if not body:
            start = at
    return start


def run(machine, pc, until, limit=60_000_000):
    cpu = MPU(memory=machine, pc=pc)
    cpu.sp = 0xF0
    for _ in range(limit):
        if until(cpu):
            return cpu
        cpu.step()
    raise AssertionError(f"still running at ${cpu.pc:04x}")


def kernel_start(flash):
    """What the kernel does on a reset: find the header, show the block, go to its start."""
    machine = Machine(flash)
    assert flash.data[:2] == b"\xf2\x56", "no header"
    slot, count = flash.data[3], flash.data[2]
    for i in range(count):
        machine.map[slot + i] = 0x80 + i
    machine.ctrl = 0xB3
    return machine, int.from_bytes(flash.data[4:6], "little")


def place(block):
    return block + (block & 0x1C)


def main():
    try_with(Flash())
    try_with(Flash(0x3FFFF & ~0x8000))                  # as the first cartridge became: without A15
    print("cartridge: and the same without the address line A15")


def try_with(flash):
    forge, setup = (open(name, "rb").read() for name in sys.argv[1:3])

    machine = Machine(flash)
    start = load(machine, setup)
    last = [0, 0]

    def stopped(cpu):                   # it ends in a loop to itself
        last[1] = last[1] + 1 if cpu.pc == last[0] else 0
        last[0] = cpu.pc
        return last[1] > 5
    run(machine, start, stopped)
    assert machine.line(17).startswith("Done, and checked"), machine.line(17)
    blocks = machine.ram[0x40000]
    used = {place(b): b for b in range(blocks)}
    for b in range(32):
        there = bytes(flash.data[b * 8192:b * 8192 + 8192])
        if b in used:
            assert there == bytes(machine.ram[0x42000 + used[b] * 8192:0x44000 + used[b] * 8192]), f"block {b}"
        else:
            assert there == b"\xa5" * 8192, f"it wrote in block {b} too"
    print("cartridge: installed, checked, and nothing else changed")

    want = bytearray(0x10000)
    entry = None
    for at, body in segments(forge):
        want[at:at + len(body)] = body
        entry = entry if body else at
    machine, start = kernel_start(flash)
    cpu = run(machine, start, lambda c: c.pc == entry)
    for at, body in segments(forge):
        assert machine.ram[at:at + len(body)] == body, f"wrong at ${at:04x}"
    assert machine.map == list(range(8)) and machine.ctrl == 0x33 and machine.io == 0
    assert cpu.p & 4, "interrupts must still be off"
    print(f"cartridge: Forge is in memory after {cpu.processorCycles} cycles")

    for mark in (b"CROSSDEV", b"COPYFILE"):
        machine, start = kernel_start(flash)
        machine.ram[0x80:0x88] = mark
        run(machine, start, lambda c: c.pc == 0xFF18)
        name = machine.ram[0xFB] | machine.ram[0xFC] << 8
        assert bytes(machine[name:name + 5]) == b"xdev\0" and machine.ram[0xFD] == 4
        assert machine.ram[0x80:0x88] == mark, "xdev must still find it"
    print("cartridge: hands over what comes over the cable")


if __name__ == "__main__":
    main()

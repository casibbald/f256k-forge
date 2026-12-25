#!/usr/bin/env python3
"""Make the cartridge image and its installer from a program that runs from memory.

usage: make_cart.py program.pgz installer.pgz image.bin cartridge-installer.pgz

The K2's kernel starts the first program it finds on a cartridge.  Block 0 of the image is a
small loader that the kernel shows at $A000.  It copies the program from the next blocks into
memory, where it runs just as if it came from the card, and starts it.
"""
import sys

BLOCK = 8192
LOADER = 0xA000
FIRST = 0x0200          # what lies below belongs to the kernel and the stack
LAST = 0x8000           # the loader looks at the cartridge through $8000-$9FFF
IMAGE_AT = 0x040000     # where the installer finds the image in memory
NAME, ABOUT = b"forge", b"Forge, a small desktop"


def segments(pgz):
    if pgz[:1] != b"Z":
        raise ValueError("not a PGZ file (24-bit variant)")
    p = 1
    while p < len(pgz):
        at = int.from_bytes(pgz[p:p + 3], "little")
        size = int.from_bytes(pgz[p + 3:p + 6], "little")
        yield at, pgz[p + 6:p + 6 + size]
        p += 6 + size


class Code:
    """Just enough of an assembler: bytes, labels, and references filled in at the end."""

    def __init__(self, origin):
        self.origin, self.out, self.labels, self.fixes = origin, bytearray(), {}, []

    def here(self):
        return self.origin + len(self.out)

    def label(self, name):
        self.labels[name] = self.here()

    def op(self, *parts):
        for part in parts:
            if isinstance(part, int):
                self.out.append(part)
            elif isinstance(part, bytes):
                self.out += part
            else:               # "abs name", "rel name", "lo name", "hi name"
                kind, name = part.split()
                self.fixes.append((len(self.out), kind, name))
                self.out += bytes(2 if kind == "abs" else 1)

    def done(self):
        for at, kind, name in self.fixes:
            value = self.labels[name]
            if kind == "abs":
                self.out[at:at + 2] = value.to_bytes(2, "little")
            elif kind == "rel":
                away = value - (self.origin + at + 1)
                assert -128 <= away <= 127, name
                self.out[at] = away & 255
            else:
                self.out[at] = value & 255 if kind == "lo" else value >> 8
        return bytes(self.out)


def loader(blocks, entry):
    """Block 0: the header the kernel looks for, then the loader."""
    c = Code(LOADER)
    c.op(0xF2, 0x56, 1, LOADER >> 13, "abs start", 1, 0, 0, 0)
    c.op(NAME + b"\0" + b"\0" + ABOUT + b"\0")
    c.label("crossdev"); c.op(b"CROSSDEV")
    c.label("copyfile"); c.op(b"COPYFILE")
    c.label("xdev"); c.op(b"xdev\0")

    # A program or a file sent over the USB cable waits in memory, marked at $80.  "xdev" in
    # the K2's own flash takes it from there, but the cartridge gets its turn first: hand over.
    c.label("start")
    for name in ("crossdev", "copyfile"):
        c.op(0xA2, 7)                           # ldx #7
        c.label(name + "_next")
        c.op(0xBD, "abs " + name)               # lda name,x
        c.op(0xD5, 0x80)                        # cmp $80,x
        c.op(0xD0, "rel not_" + name)           # bne not_name
        c.op(0xCA)                              # dex
        c.op(0x10, f"rel {name}_next")          # bpl name_next
        c.op(0x4C, "abs hand_over")             # jmp hand_over
        c.label("not_" + name)
    c.op(0x4C, "abs load")                      # jmp load

    c.label("hand_over")
    c.op(0xA9, "lo xdev", 0x85, 0xFB)           # the kernel's buf, and buflen
    c.op(0xA9, "hi xdev", 0x85, 0xFC)
    c.op(0xA9, 4, 0x85, 0xFD)
    c.op(0x20, 0x18, 0xFF)                      # jsr RunNamed: comes back only if there is none

    # Copy.  $02/$03 = from (at $8000), $04/$05 = to, $06 = cartridge block, $07 = blocks left.
    c.label("load")
    c.op(0x78)                                  # sei
    c.op(0xA9, 0xB3, 0x85, 0x00)                # the memory map at $08-$0F, open to changes
    c.op(0xA5, 0x0D, 0x1A, 0x85, 0x06)          # the block after this one
    c.op(0xA9, blocks, 0x85, 0x07)
    c.op(0xA9, FIRST & 255, 0x85, 0x02, 0x85, 0x04)
    c.op(0xA9, FIRST >> 8, 0x85, 0x05)
    c.op(0xA9, 0x80 + (FIRST >> 8), 0x85, 0x03)
    c.op(0xA0, 0)                               # ldy #0
    c.label("block")
    c.op(0xA5, 0x06, 0x85, 0x0C)                # show it at $8000
    c.label("byte")
    c.op(0xB1, 0x02, 0x91, 0x04, 0xC8)          # lda (from),y / sta (to),y / iny
    c.op(0xD0, "rel byte")
    c.op(0xE6, 0x05, 0xE6, 0x03)                # the next page
    c.op(0xA5, 0x03, 0xC9, 0xA0)
    c.op(0xD0, "rel byte")
    c.op(0xA9, 0x80, 0x85, 0x03)
    c.op(0xE6, 0x06, 0xA5, 0x06, 0x29, 0x04)    # the next block, but never one of the address line A15 (place() in
    c.op(0xF0, "rel no_a15")                    # tools/k2/cart_install.c): after 0-3 come 8-11, then 16-19 ...
    c.op(0xA5, 0x06, 0x18, 0x69, 0x04, 0x85, 0x06)
    c.label("no_a15")
    c.op(0xC6, 0x07)
    c.op(0xD0, "rel block")

    # The last step takes the loader itself away, so it runs from ordinary memory.
    c.op(0xA9, 4, 0x85, 0x0C)                   # memory at $8000 again
    c.op(0xA2, "lo leave_size")
    c.label("leave_next")
    c.op(0xBD, "abs leave_less_1")              # lda leave-1,x
    c.op(0x9D, 0xFF, 0x9E)                      # sta $9F00-1,x
    c.op(0xCA)
    c.op(0xD0, "rel leave_next")
    c.op(0x4C, 0x00, 0x9F)
    c.label("leave")
    c.op(0xA9, 5, 0x85, 0x0D)                   # memory at $A000 again
    c.op(0xA9, 0x33, 0x85, 0x00)                # the map closed
    c.op(0x64, 0x01)                            # the registers, not the screen
    c.op(0x4C, entry & 255, entry >> 8)
    c.labels["leave_size"] = c.here() - c.labels["leave"]
    c.labels["leave_less_1"] = c.labels["leave"] - 1
    code = c.done()
    return code + b"\xff" * (BLOCK - len(code))


def image(pgz):
    memory, entry, top = bytearray(b"\xff" * LAST), None, 0
    for at, body in segments(pgz):
        if not body:
            entry = at
            continue
        if at < FIRST or at + len(body) > LAST:
            raise ValueError(f"${at:04x}-${at + len(body):04x} does not fit in ${FIRST:04x}-${LAST:04x}")
        memory[at:at + len(body)] = body
        top = max(top, at + len(body))
    if entry is None:
        raise ValueError("the program has no start address")
    blocks = -(-top // BLOCK)
    return loader(blocks, entry) + bytes(memory[:blocks * BLOCK])


def installer(pgz, cartridge):
    """The installer program, with the image laid in memory above it."""
    out, end = bytearray(b"Z"), b""
    for at, body in segments(pgz):
        part = at.to_bytes(3, "little") + len(body).to_bytes(3, "little") + body
        if body:
            out += part
        else:
            end = part
    data = bytes([len(cartridge) // BLOCK]) + bytes(BLOCK - 1) + cartridge
    for i in range(0, len(data), BLOCK):
        out += (IMAGE_AT + i).to_bytes(3, "little") + BLOCK.to_bytes(3, "little") + data[i:i + BLOCK]
    return bytes(out) + end


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    program, setup = (open(name, "rb").read() for name in sys.argv[1:3])
    cartridge = image(program)
    open(sys.argv[3], "wb").write(cartridge)
    open(sys.argv[4], "wb").write(installer(setup, cartridge))
    print(f"{sys.argv[3]}: {len(cartridge) // BLOCK} blocks of the cartridge's 32")


if __name__ == "__main__":
    main()

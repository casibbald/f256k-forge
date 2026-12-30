#!/usr/bin/env python3
"""Turn assets/font.txt and assets/icons.txt into src/gen_assets.h.  Only the standard library.

usage: make_assets.py [output.h assets/icons.txt icons.txt]     a program's own file: its own icons, after those of
                                                                 Forge's that it asks for with "borrow <name>", or
                                                                 of another program: "borrow <name> from <its folder>"
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SIZE = 24                       # an icon's width and height: 6 x 6 text cells
EDGE = 4                        # more of what it stands on, all round: the K2 shows a line of the ground
                                # where see-through paper meets opaque paper, and this is behind it
                                # (the program puts it round them: src/plat_k2.c)


def read_font(path):
    font = bytearray(2048)
    for number, line in enumerate(path.read_text().splitlines(), 1):
        if not line or line.startswith("# ") and set(line[2:]) - set("#./"):    # (the letter # has a line of its own)
            continue
        key, rows = line.split(" ", 1)
        code = int(key) if len(key) > 1 else ord(key)
        rows = rows.replace(" ", "/").split("/")
        if len(rows) > 8 or any(len(r) > 8 or set(r) - set("#.") for r in rows):
            sys.exit(f"{path}:{number}: a character is at most 8 rows of 8, of # and .")
        for y, row in enumerate(rows):
            for x, dot in enumerate(row):
                if dot == "#":
                    font[code * 8 + y] |= 0x80 >> x
    for n in range(16):             # 160 to 175: quarters of a cell, for letters four times as large
        for y in range(8):
            bits = n >> 2 if y < 4 else n & 3
            font[(160 + n) * 8 + y] = (0xF0 if bits & 2 else 0) | (0x0F if bits & 1 else 0)
    return font


def read_icons(path, colours, borrowed):
    icons = []
    for number, line in enumerate(path.read_text().splitlines(), 1):
        if not line or line.startswith("#"):
            continue
        word = line.split()
        if word[0] == "colour":                 # colour <letter> <index>
            colours[word[1]] = int(word[2])
        elif word[0] == "borrow":
            borrowed.append((word[1], word[3] if len(word) > 3 else None))
        elif word[0] == "icon":
            icons.append((word[1], []))
        elif len(line) == SIZE and all(c in colours for c in line):
            icons[-1][1].append([colours[c] for c in line])
        else:
            sys.exit(f"{path}:{number}: want {SIZE} known letters, got {line!r}")
    for name, rows in icons:
        if len(rows) != SIZE:
            sys.exit(f"{path}: {name} has {len(rows)} rows, not {SIZE}")
    return icons


def c_bytes(data):
    return ",\n".join("\t" + ",".join(str(b) for b in data[i:i + 24]) for i in range(0, len(data), 24))


def packed(rows):
    """a byte for up to 16 dots of a colour: how many, less one, in its upper half"""
    dots, out, i = sum(rows, []), [], 0
    while i < len(dots):
        n = 1
        while n < 16 and i + n < len(dots) and dots[i + n] == dots[i]:
            n += 1
        out.append((n - 1) << 4 | dots[i])
        i += n
    return out


def main():
    font = read_font(ROOT / "assets/font.txt")
    colours, icons, borrowed = {}, [], []       # borrowed: a list for each file
    output = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "src/gen_assets.h"
    for path in map(Path, sys.argv[2:] or [ROOT / "assets/icons.txt"]):
        borrowed.append([])
        icons.append(read_icons(path, colours, borrowed[-1]))
    if borrowed[-1]:
        shelf = {None: dict(icons[0])}
        for _, folder in borrowed[-1]:
            if folder not in shelf:
                theirs = read_icons(ROOT / "programs" / folder / "icons.txt", dict(colours), [])
                # what is see-through there is what the icon stands on here
                shelf[folder] = {name: [[dot or 1 for dot in row] for row in rows] for name, rows in theirs}
        asked = [(name, shelf[folder][name]) for name, folder in borrowed[-1]]
        icons = [asked, icons[1]] if len(icons) == 2 else [icons[0], asked]
    elif len(icons) == 2:
        icons[0] = []
    icons = sum(icons, [])
    out = ["/* Made by tools/make_assets.py from assets/: do not edit. */",
           "#ifndef GEN_ASSETS_H", "#define GEN_ASSETS_H", "", f"#define ICON_EDGE {EDGE}", f"#define ICON_SIZE {SIZE + 2 * EDGE}"]
    out += [f"#define ICON_{name.upper()} {i}" for i, (name, _) in enumerate(icons)]
    out += [f"#define ICONS {len(icons)}", "",
            "#ifdef FONT_APART               /* programs/kit/machine.h */", "#pragma data(letters)", "#endif",
            "#ifdef __OSCAR64C__              /* src/plat_k2.c keeps lists where it is empty */", "static unsigned char", "#else", "static const unsigned char", "#endif", "gen_font[2048] = {", c_bytes(font), "};",
            "#ifdef FONT_APART", "#pragma data(data)", "#endif", "",
            "/* Two dots in a byte, the left one in its upper half; without the edge. */",
            "#ifndef ICONS_PACKED", "#define ICON_BYTES 288", "#ifndef ICONS_APART            /* else tools/pgz_split.py takes them from here */",
            "static const unsigned char gen_icons[ICONS][ICON_BYTES] = {"]
    out += ["{" + c_bytes([row[x] << 4 | row[x + 1] for row in rows for x in range(0, SIZE, 2)]) + "}," for _, rows in icons]
    out += ["};", "#endif", "#else", "/* Runs of dots of one colour: how many, less one, in the upper half; one icon after the other. */",
            "static const unsigned char gen_packed[] = {", c_bytes(sum((packed(rows) for _, rows in icons), [])), "};", "#endif", "", "#endif", ""]
    output.write_text("\n".join(out))


if __name__ == "__main__":
    main()

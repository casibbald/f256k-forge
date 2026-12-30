#!/usr/bin/env python3
"""Turn a program's says.txt into gen_says.h: what it says, in each language, in the font's own code.
usage: make_says.py says.txt gen_says.h [TUTOR]
With a name: TUTOR_... and tutor_words, for a second list in one program; its // is the end of a line."""
import sys
from pathlib import Path


def in_font(text, where):
    out = ""
    for c in text:
        n = ord(c)
        if 0x410 <= n <= 0x44F:
            out += "\\%03o" % (n - 0x410 + 192)
        elif c == "\n":
            out += "\\n"
        elif 32 <= n < 127 and c not in '"\\':
            out += c
        else:
            sys.exit(f"{where}: the font has no {c!r}")
    return f'"{out}"'


name = sys.argv[3] if len(sys.argv) > 3 else ""
one, many, words = (name, name + "S", name.lower() + "_words") if name else ("SAY", "SAYS", "say_words")
rows = []
for number, line in enumerate(Path(sys.argv[1]).read_text(encoding="utf-8").splitlines(), 1):
    if not line or line.startswith("#"):
        continue
    row = [part.strip() for part in line.split("|")]
    if name:
        row = [part.replace("//", "\n") for part in row]
    if rows and len(row) != len(rows[0]):
        sys.exit(f"{sys.argv[1]}:{number}: a word for every language, please")
    rows.append(row)
out = [f"/* Made by tools/make_says.py from {Path(sys.argv[1]).name}: do not edit. */", f"#ifndef GEN_{many}_H", f"#define GEN_{many}_H", "",
       f"#define {name + '_' if name else ''}LANGUAGES {len(rows[0]) - 1}", "enum {"]
out += [f"\t{one}_{r[0]}," for r in rows] + [f"\t{many}", "};", "", f"static const char *const {words}[{len(rows[0]) - 1 if name else 'LANGUAGES'}][{many}] = {{"]
for k in range(1, len(rows[0])):
    out += ["\t{"] + [f"\t\t{in_font(r[k], r[0])}{',' if r is not rows[-1] else ''}" for r in rows] + ["\t}" + ("," if k < len(rows[0]) - 1 else "")]
out += ["};", "", "#endif", ""]
Path(sys.argv[2]).write_text("\n".join(out))

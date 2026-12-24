#!/usr/bin/env python3
"""Turn a program's says.txt into gen_says.h: what it says, in each language, in the font's own code.
usage: make_says.py says.txt gen_says.h"""
import sys
from pathlib import Path


def in_font(text, where):
    out = ""
    for c in text:
        n = ord(c)
        if 0x410 <= n <= 0x44F:
            out += "\\%03o" % (n - 0x410 + 192)
        elif 32 <= n < 127 and c not in '"\\':
            out += c
        else:
            sys.exit(f"{where}: the font has no {c!r}")
    return f'"{out}"'


rows = []
for number, line in enumerate(Path(sys.argv[1]).read_text(encoding="utf-8").splitlines(), 1):
    if not line or line.startswith("#"):
        continue
    row = [part.strip() for part in line.split("|")]
    if rows and len(row) != len(rows[0]):
        sys.exit(f"{sys.argv[1]}:{number}: a word for every language, please")
    rows.append(row)
out = ["/* Made by tools/make_says.py from says.txt: do not edit. */", "#ifndef GEN_SAYS_H", "#define GEN_SAYS_H", "",
       f"#define LANGUAGES {len(rows[0]) - 1}", "enum {"]
out += [f"\tSAY_{r[0]}," for r in rows] + ["\tSAYS", "};", "", "static const char *const say_words[LANGUAGES][SAYS] = {"]
for k in range(1, len(rows[0])):
    out += ["\t{"] + [f"\t\t{in_font(r[k], r[0])}{',' if r is not rows[-1] else ''}" for r in rows] + ["\t}" + ("," if k < len(rows[0]) - 1 else "")]
out += ["};", "", "#endif", ""]
Path(sys.argv[2]).write_text("\n".join(out))

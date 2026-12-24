#!/usr/bin/env python3
"""Turn a program's words.txt into gen_words.h: lists of words and lists of sentences, in the font's own code.
usage: make_words.py words.txt gen_words.h"""
import sys
from pathlib import Path

lists = {}
name = None
for number, line in enumerate(Path(sys.argv[1]).read_text(encoding="utf-8").splitlines(), 1):
    if not line or line.startswith("#"):
        continue
    if line.startswith("["):
        name = line.strip("[]").replace(" ", "_")
        lists[name] = []
        continue
    for item in [line] if name.endswith("sentences") else line.split():
        text = ""
        for c in item:
            n = ord(c)
            if 0x410 <= n <= 0x44F:
                text += "\\%03o" % (n - 0x410 + 192)
            elif 32 <= n < 127 and c not in '"\\':
                text += c
            else:
                sys.exit(f"{sys.argv[1]}:{number}: the font has no {c!r}")
        if item in lists[name]:
            sys.exit(f"{sys.argv[1]}:{number}: {item} is there twice")
        lists[name].append((item, text))
out = ["/* Made by tools/make_words.py from words.txt: do not edit. */", "#ifndef GEN_WORDS_H", "#define GEN_WORDS_H", ""]
for name, items in lists.items():
    out += [f"#define {name.upper()} {len(items)}", f"static const char *const {name}[{name.upper()}] = {{"]
    out += [f'\t"{text}"{"," if k < len(items) - 1 else ""}' for k, (_, text) in enumerate(items)] + ["};", ""]
Path(sys.argv[2]).write_text("\n".join(out + ["#endif", ""]))

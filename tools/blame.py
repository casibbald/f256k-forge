#!/usr/bin/env python3
"""oscar64 has crashed: which function does it crash on?  Empties functions and tries again,
until only those are left that must be empty.

usage: blame.py programs/turtle          (from the top of the project)
"""
import concurrent.futures
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

folder = Path(sys.argv[1])
HEAD = re.compile(r"^((?:static )?(?:const )?(?:void|u8|u16|u32|int|long|char)) \*?(\w+)\([^;{]*\)(?:[ \t]*/\*.*\*/)?\n\{\n", re.M)


def compiles(program):
    r = subprocess.run(["third_party/oscar64/bin/oscar64", "-tm=f256k", "-n", "-i=third_party/f256lib-oscar64/f256lib", "-i=src",
                        "-i=programs/kit", f"-o={program}/o.pgz", f"{program}/main.c"], capture_output=True, text=True)
    global last
    last = r.stdout[-600:]
    return r.returncode


def emptied(text, names):
    """The text with the bodies of these functions taken out."""
    for match in reversed(list(HEAD.finditer(text))):
        if match[2] in names:
            rest = "" if match[1].endswith("void") else "\treturn 0;"
            text = text[:match.end()] + rest + text[text.index("\n}\n", match.end()):]
    return text


def works_without(names):
    with tempfile.TemporaryDirectory(dir="programs") as place:      # beside the others: "../kit" must be there
        shutil.copytree(folder, place, dirs_exist_ok=True)
        shutil.copytree("programs/kit", Path(place) / "kit")
        for f in list(Path(place).glob("*.c")) + [Path(place) / "kit/kit.c", Path(place) / "kit/page_k2.c"]:
            text = emptied(f.read_text(), names).replace("../../src/", "../../../src/" if f.parent.name == "kit" else "../../src/")
            if f.name == "main.c":
                text = text.replace('"../kit/kit.c"', '"kit/kit.c"').replace('"../kit/page_k2.c"', '"kit/page_k2.c"')
            f.write_text(text)
        return compiles(place) == 0


files = [f for f in sorted(folder.glob("*.c")) if f.name != "main.c"] + [Path("programs/kit/kit.c"), Path("programs/kit/page_k2.c")]
every = [m[2] for f in files for m in HEAD.finditer(f.read_text())]
print(f"{len(every)} functions; as it is: {works_without([])}; without them all: {works_without(every)}")

if not works_without(every):
    sys.exit(last or "it is not a function: look at the data")

# Take away less and less, as long as it goes on working: what is left is to blame.
blamed, size = every, max(1, len(every) // 8)
with concurrent.futures.ThreadPoolExecutor(8) as pool:
    while True:
        parts = [blamed[i:i + size] for i in range(0, len(blamed), size)]
        tries = [[n for n in blamed if n not in part] for part in parts]
        good = next((t for t, ok in zip(tries, pool.map(works_without, tries)) if ok), None)
        if good is not None:
            blamed = good
        elif size == 1:
            break
        else:
            size = max(1, size // 2)
print("to blame:", ", ".join(blamed))

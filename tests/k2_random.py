"""Random keys for the programs as the K2 gets them (k2_sim.py): is every screen right after every key?

usage: k2_random.py program runs
"""
import pathlib
import random
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ARROWS = ["<up>", "<down>", "<left>", "<right>", "<enter>", "<enter>", "<enter>", "<bs>", "<2>"]
EDIT = ["<up>", "<down>", "<left>", "<right>", "<home>", "<end>", "<bs>", "<del>", "<enter>", "<enter>", "<tab>", "<9>"] + [
    "ab ", "cde", "f ", "1", "long words here and ", "<s-up>", "<s-down>", "<s-left>", "<s-right>", "<c-left>", "<c-right>", "<c-up>", "<c-down>",
    "<c-c>", "<c-v>", "<c-v>", "<c-x>", "<c-z>", "<c-z>", "<c-a>", "<c-g>", "<stop><right><down>", "<stop><right><right><enter>"]
SPELL = "/Games/Educational/Spelling B"
PROGRAMS = {
    "turtle": ("<enter>fast<enter>", ARROWS + [
        "<tab>", "forward 30 ", "right 77 ", "repeat 3 [", "] ", "fast<enter>", "sq 20 ", "to sq n<enter>", "repeat 4 [fd n rt 90]<enter>",
        "end<enter>", "if ", "count > 1 ", "[", "colour count ", "edit sq<enter>", "let n 7*3/2-9 ", "n ", "(2+3)*4 ", "-", "random 9 ",
        "width 4 ", "home ", "clear ", "words<enter>", "back 12 left 200 ", "foo "], []),
    "sums": ("", ARROWS + list("0123456789") + ["<20>"], []),
    "drafts": ("<enter>", ARROWS + ["<tab>", "<tab>", "b", "<9>", "<9>"], []),
    "chess": ("<enter>", ARROWS + ["<tab>", "<tab>", "<tab>", "b", "<9>", "<9>"], []),
    "chess-lessons": ("<up><up>", ARROWS + ["<tab>", "<tab>", "b", "t"], []),
    "chess-promotes": ("<enter>", ARROWS + ["<tab>", "<tab>", "<tab>", "t"],
                       ["/System/names.txt=tests/child/names.txt", "/System/1-chess.txt=tests/child/1-promote.txt"]),
    "paint": ("<enter>", [f"<+{a}><{n}><-{a}>" for a in ("up", "down", "left", "right") for n in (12, 30)]
              + [f"<+space><+{a}><{n}><-{a}><-space>" for a in ("up", "down", "left", "right") for n in (14, 25)]
              + ["<+up><+right><25><-up><-right>", "<+down><+left><25><-down><-left>"]
              + ["<space>"] * 8 + ["u", "<bs>", "<tab><right><enter>", "<tab><down><enter>", "<tab><left><left><enter>", "<tab><up><enter>",
                 "...", ",", "1", "4", "6", "8", "9", "m<right><down><left><enter>", "a"], []),
    "four": ("<enter>", ARROWS + ["<enter>", "<9>", "<16>", "<16>", "<16>", "1", "2", "3", "5", "6", "7", "t"], []),
    "four-two": ("<up><up><up><up><up><right><up><up><enter>", ARROWS + ["<enter>", "<9>", "<12>", "<12>", "1", "2", "3", "5", "6", "7", "t", "h"], []),
    "typing": ("<enter>", ["fff ", "jjj ", "fjf ", "jfj ", "f", "j", "f", "j", " ", "q", "<9>", "<16>", "<enter>"], []),
    "typing-rain": ("<up><enter>", ["f", "j", "d", "k", "s", "l", "a", "<9>", "<16>", "<16>", "<25>", "<enter>"], []),
    "typing-bds": ("<enter>", list("asdfghjkl;qwertyuiopzxcvbnm,.AK ") + ["<16>", "<enter>", "<bs>"],
                   ["/System/names.txt=tests/child/names.txt", "/System/1-typing.txt=tests/child/1-typing.txt"]),
    "editor": ("<enter>", EDIT + ["<c-b>", "<c-i>", "<c-u>", "<c-t>"], []),
    "editor-basic": ("<down><down><enter>", EDIT + ["print ", "for ", '"', "' ", "<c-k>", "<c-r>"], []),
    "editor-pascal": ("<down><down><down><enter>", EDIT + ["begin", "end;", "{ ", "} ", "(*", "*)", "'"], []),
    "editor-tutor": ("<down><down><down><enter>x<c-h>", ARROWS + ["<enter>", "<enter>", "<c-h>", "<bs>", "loop ", "draw ", "help me with this ", "why", " ", "<c-up>", "<c-down>",
                                                              "<20>", "<20>", "<40>", "<stop>", "<c-k>", "<c-t>"], []),
    "editor-open": ("", ARROWS + ["<c-o>", "<c-o>", "<c-s>", "a", "<c-z>", "<c-n>"],
                    ["/System/names.txt=tests/child/names.txt", "/Documents/whales.rtf=tests/child/whales.rtf", "/Projects/hello.bas=tests/child/hello.bas"]),
    "memory": ("", ARROWS + ["<enter>", "<space>", "<9>", "<16>", "<16>"], []),
    "memory-letters": ("<down><right><right><down><right><down><right><down><right><down><down><enter>", ARROWS + ["<space>", "<9>", "<16>", "<16>"], []),
    "memory-sums": ("<up><up><right><right><up><right><right><up><up><left><down><down><down><down><down><enter>", ARROWS + ["<space>", "<9>", "<16>"],
                    ["/System/names.txt=tests/child/names.txt", "/System/1-memory.txt=tests/child/1-memory.txt"]),
    "spelling": ("", ARROWS + list("aeiourstlnbd") + ["<50>", "<bs>", "<space>", "<tab>"],
                 [f"{SPELL}=programs/spelling-b/languages"]),
}


def run(job):
    name, seed = job
    start, some, files = PROGRAMS[name]
    program = name.partition("-")[0]
    random.seed(f"{name} {seed}")
    keys = start + "".join(random.choice(some) for _ in range(120))
    r = subprocess.run([sys.executable, "tests/k2_sim.py", f"build/{program}.pgz", f"build/{program}_prog_test", keys, *files],
                       capture_output=True, text=True)
    return keys, r.returncode, (r.stdout + r.stderr)[-900:]


name, runs = sys.argv[1], int(sys.argv[2])
with ThreadPoolExecutor(8) as pool:
    for keys, code, said in pool.map(run, [(name, n) for n in range(runs)]):
        if code:
            sys.exit(f"{keys}\n{said}")
print(f"{name}: {runs} times 120 random keys, and every screen is right")

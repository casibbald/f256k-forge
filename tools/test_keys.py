#!/usr/bin/env python3
"""Names of keys to build/test_keys.h, for "make try": test_keys.py break down right enter "" """
import sys

KEYS = {"home": 1, "left": 2, "break": 3, "stop": 3, "end": 5, "right": 6, "backspace": 8, "tab": 9,
        "enter": 13, "down": 14, "up": 16, "esc": 27, "space": 32}


def main():
    codes = [KEYS.get(word) or ord(word) for word in sys.argv[1:]]
    print("static const unsigned char test_keys[] = {", ", ".join(str(c) for c in codes + [0]), "};")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Read the K2's memory over the USB debug port, for finding faults.

usage: peek.py port address length [address length ...]      (hexadecimal)

The K2 stops while it is read and restarts afterwards.  The port is asked for 128 bytes at a
time: a request for 2 KB once stopped it answering until a reset.
"""
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent.parent / "third_party/FoenixMgr/FoenixMgr"))
import foenix  # noqa: E402

STEP = 128


def main():
    if len(sys.argv) < 4 or len(sys.argv) % 2:
        sys.exit(__doc__)
    numbers = [int(a, 16) for a in sys.argv[2:]]
    port = foenix.FoenixDebugPort()
    port.open(sys.argv[1])
    try:
        port.enter_debug()
        for at, length in zip(numbers[::2], numbers[1::2]):
            for i in range(0, length, STEP):
                data = port.read_block(at + i, min(STEP, length - i))
                for j in range(0, len(data), 32):
                    row = data[j:j + 32]
                    print(f"{at + i + j:06x} {row.hex(' ')}  " + "".join(chr(c) if 32 <= c < 127 else "." for c in row))
        port.exit_debug()
    finally:
        port.close()


if __name__ == "__main__":
    main()

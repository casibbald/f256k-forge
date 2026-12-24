#!/usr/bin/env python3
"""Start a K2 again over the USB debug port when a cable access has left it dead.

usage: revive.py port

The port's reset does not put the memory map back.  If the program had something other than the kernel in
$E000-$FFFF at that moment (as the picture routines of Piano Coach and Xenon 2 do for the length of a line), the
CPU finds no start address and stops.  This puts one at the end of every 8 KB block below 512 KB, leading to a
few bytes at $0300 that bring the kernel back and start it.  Only RAM is written.
"""
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent.parent / "third_party/FoenixMgr/FoenixMgr"))
import foenix  # noqa: E402

START = bytes([0x78, 0xA9, 0xB3, 0x85, 0x00, 0xA9, 0x7F, 0x85, 0x0F, 0xA9, 0x00, 0x85, 0x01, 0x6C, 0xFC, 0xFF])

port = foenix.FoenixDebugPort()
port.open(sys.argv[1])
try:
    port.enter_debug()
    port.write_block(0x0300, START)
    for block in range(1, 0x40):
        port.write_block(block * 0x2000 + 0x1FFC, bytes([0x00, 0x03]))
    port.exit_debug()
finally:
    port.close()

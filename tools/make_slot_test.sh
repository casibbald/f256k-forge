#!/bin/sh
# tools/k2/slot_test.s as a program for the cable.  Needs ca65 and ld65 (cc65).
set -eu
to=$1
mkdir -p build
printf 'MEMORY { LOW: start=$1000, size=$2000, file=%%O; }\nSEGMENTS { CODE: load=LOW, type=rw; ROOM: load=LOW, type=bss; }\n' > build/slot.cfg
"${CA65:-ca65}" -I tools/bigload tools/k2/slot_test.s -o build/slot.o
"${LD65:-ld65}" -C build/slot.cfg build/slot.o -o build/slot.bin
python3 -c '
import sys
code = open(sys.argv[1], "rb").read()
at = (0x1000).to_bytes(3, "little")
open(sys.argv[2], "wb").write(b"Z" + at + len(code).to_bytes(3, "little") + code + at + bytes(3))
' build/slot.bin "$to"

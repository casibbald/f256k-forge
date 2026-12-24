#!/bin/sh
# Start a program on the K2 over its USB debug port, in memory: nothing on the card or in flash
# is changed.  The uploader reads its settings from the current folder, so it runs in build/.
set -eu
port=$1
program=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
here=$(cd "$(dirname "$0")/.." && pwd)
[ -n "$port" ] || { echo "No K2 found: connect it with a USB-A to USB-C cable, or give PORT=..." >&2; exit 1; }
python=python3
[ -x "$here/.venv/bin/python" ] && python="$here/.venv/bin/python"
cp "$here/scripts/foenixmgr.ini" "$here/build/foenixmgr.ini"
cd "$here/build"
exec "$python" -B "$here/third_party/FoenixMgr/FoenixMgr/fnxmgr.py" --port "$port" --run-pgz "$program"

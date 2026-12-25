#!/bin/sh
# Put the programs on the K2's SD card in this Mac.  First the whole card is copied to a folder next to the project.
# Nothing on the card is deleted: the children's names and work stay.
set -eu
card=${1:-/Volumes/F256K2}
here=$(cd "$(dirname "$0")/.." && pwd)
from=$here/build/card
[ -d "$card/Applications" ] || { echo "No K2 card at $card" >&2; exit 1; }
[ -d "$from/Applications" ] || { echo "Nothing is built yet: make" >&2; exit 1; }

kept=$(dirname "$here")/f256k-sd-backup-$(date +%Y-%m-%d-%H%M%S)
mkdir "$kept"
# (Not with rsync: the Mac's does not see these cards.  This card has an entry named with character 1 that is not there.)
for one in "$card"/*; do [ -e "$one" ] && cp -RX "$one" "$kept/"; done
for one in "$kept"/*; do
	diff -rq --exclude='.*' "$card/${one##*/}" "$one" || { echo "The backup is not the same: nothing was copied" >&2; exit 1; }
done
echo "Backup: $kept"

export COPYFILE_DISABLE=1
cd "$from"
for program in Applications/*/; do
	program=${program%/}
	mkdir -p "$card/$program"
	cp -RX "$program/." "$card/$program/"
done
find "$card/Applications" "$card/System" -name '._*' -exec rm -f {} + 2>/dev/null || true
sync
cd "$from"
find Applications -type f ! -name '.*' | while read -r f; do cmp "$f" "$card/$f" || echo "$f" >> "$here/build/card-wrong"; done
[ ! -s "$here/build/card-wrong" ] || { rm -f "$here/build/card-wrong"; echo "Some files are not the same on the card" >&2; exit 1; }
echo "On the card, and compared: $(find Applications -type f ! -name '.*' | wc -l | tr -d ' ') files"
ls "$card/Applications"

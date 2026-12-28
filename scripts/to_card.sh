#!/bin/sh
# Put the programs on the K2's SD card in this Mac.  First the whole card is copied to a folder next to the project.
# Nothing on the card is deleted: the children's names and work stay.  Programs from before there were kinds move to theirs.
set -eu
card=${1:-/Volumes/F256K2}
here=$(cd "$(dirname "$0")/.." && pwd)
from=$here/build/card
[ -d "$card/System" ] || [ -d "$card/Applications" ] || { echo "No K2 card at $card" >&2; exit 1; }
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
move() {                # name, kind
	[ -d "$card/Applications/$1" ] || return 0
	[ ! -e "$card/$2/$1" ] || { echo "Both are there, and stay: Applications/$1 and $2/$1" >&2; return 0; }
	mkdir -p "$card/$2"
	mv "$card/Applications/$1" "$card/$2/$1"
	echo "Moved: $1 to $2"
}
for one in "Piano Coach" "Spelling B" Sums Typing; do move "$one" Games/Educational; done
for one in Chess Drafts "Four in a Row"; do move "$one" "Games/Board Games"; done
for one in Gods "Prince of Persia"; do move "$one" Games/Platform; done
for one in Pascal Turtle; do move "$one" Applications/Programming; done
move "Xenon 2" Games/Action
move Memory Games/Puzzles
move Paint Applications/Creativity
move Editor Applications/Productivity
move "Wi-Fi Test" Applications/Utilities

cd "$from"
for program in */*/*/; do
	program=${program%/}
	mkdir -p "$card/$program"
	find "$program" -type d | while read -r d; do mkdir -p "$card/$d"; done
	find "$program" -type f ! -name '.*' | while read -r f; do
		case $f in */ours.txt) [ -s "$card/$f" ] && continue ;; esac    # the family's own words
		cp -X "$f" "$card/$f"
	done
done
find "$card/Games" "$card/Applications" "$card/System" -name '._*' -exec rm -f {} + 2>/dev/null || true
sync
cd "$from"
find Games Applications -type f ! -name '.*' | while read -r f; do case $f in */ours.txt) continue ;; esac; cmp "$f" "$card/$f" || echo "$f" >> "$here/build/card-wrong"; done
[ ! -s "$here/build/card-wrong" ] || { rm -f "$here/build/card-wrong"; echo "Some files are not the same on the card" >&2; exit 1; }
echo "On the card, and compared: $(find Games Applications -type f ! -name '.*' | wc -l | tr -d ' ') files"
cd "$card" && ls -d Games/*/* Applications/*/*

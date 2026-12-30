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

# What is not to be there any more: a list beside the community's games, "Games/Kind/Name" a line.  It is in the backup.
gone=$(dirname "$here")/f256k-community/gone.txt
if [ -f "$gone" ]; then
	while read -r one; do
		case $one in Games/*/*|Applications/*/*) ;; *) continue ;; esac
		case $one in *..*) continue ;; esac
		[ -d "$card/$one" ] && [ -d "$kept/$one" ] || continue
		rm -rf "$card/$one"
		rmdir "$card/${one%/*}" 2>/dev/null || true
		echo "Taken off: $one"
	done < "$gone"
fi

# Ours, and what others made: the community's games are in a folder of their own beside this one, if there is one.
others=$(dirname "$here")/f256k-community/card
rm -f "$here/build/card-wrong"
number=0
pascal=$(dirname "$here")/f256k-pascal/build/card       # the Editor runs Pascal programs with it
for from in "$from" "$pascal" "$others"; do
	[ -d "$from" ] || continue
	cd "$from"
	for program in */*/*/; do
		program=${program%/}
		find "$program" -type d | while read -r d; do mkdir -p "$card/$d"; done
		find "$program" -type f ! -name '.*' | while read -r f; do
			case $f in */ours.txt|*/dpaint.dat) [ -s "$card/$f" ] && continue ;; esac    # the family's own words and pictures
			cp -X "$f" "$card/$f"
		done
	done
	find "$card/Games" "$card/Applications" "$card/System" -name '._*' -exec rm -f {} + 2>/dev/null || true
	sync
	find * -type f ! -name '.*' | while read -r f; do
		case $f in */ours.txt|*/dpaint.dat) continue ;; esac
		cmp "$f" "$card/$f" || echo "$f" >> "$here/build/card-wrong"
	done
	number=$((number + $(find * -type f ! -name '.*' | wc -l)))
done
# Folders that a program wants to find, with files for it to fill: each only when the card has none yet.  Then it is the
# family's.  "Sprites" goes beside Pictures, the others into it.
ready=$(dirname "$here")/f256k-community/pictures
if [ -d "$ready" ]; then
	cd "$ready"
	find * -type d | sort | while read -r one; do
		case $one in Sprites|Sprites/*) to=$card/$one ;; *) to=$card/Pictures/$one ;; esac
		[ ! -e "$to" ] || continue
		mkdir -p "$to"
		find "$one" -maxdepth 1 -type f ! -name '.*' | while read -r f; do
			cp -X "$f" "$to/"
			cmp "$f" "$to/${f##*/}" || echo "$f" >> "$here/build/card-wrong"
		done
		find "$to" -name '._*' -exec rm -f {} + 2>/dev/null || true
		echo "New: ${to#"$card"/}"
	done
fi
[ ! -s "$here/build/card-wrong" ] || { rm -f "$here/build/card-wrong"; echo "Some files are not the same on the card" >&2; exit 1; }
echo "On the card, and compared: $number files"
cd "$card" && ls -d Games/*/* Applications/*/*

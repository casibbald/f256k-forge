#!/bin/sh
# Fetch the compiler, the hardware library and the uploader into third_party/, each at the
# version Forge is built with.
set -eu
cd "$(dirname "$0")/.."

get() {   # name, repository, commit
	path="third_party/$1"
	if [ -d "$path/.git" ] && [ "$(git -C "$path" rev-parse HEAD)" = "$3" ]; then
		return
	fi
	mkdir -p "$path"
	git init -q "$path"
	git -C "$path" fetch -q --depth 1 "https://github.com/$2.git" "$3"
	git -C "$path" checkout -q FETCH_HEAD
	echo "$path: $3"
}

get oscar64 sdwfrost/oscar64 9f73d351366b5b2001326e59cbfd3e8208d72d61
get f256lib-oscar64 sdwfrost/f256lib-oscar64 17429f491d6662a8b2bdbedcb9a412b011237e76
get FoenixMgr FoenixRetro/FoenixMgr 03197c46f9f80088c6948970c4e241cce8549a7b

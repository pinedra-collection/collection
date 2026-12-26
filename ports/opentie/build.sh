#!/bin/bash
# Export the pinned port and upstream sources without modifying cached checkouts.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
work=$(cd "$1" && pwd)
test -f "$work/runtime/lib/libGL.so" || { echo "Run the top-level build.sh WORKDIR opentie first"; exit 1; }
d=$(mktemp -d "$work/opentie-build.XXXXXX")
trap 'rm -rf "$d"' EXIT
source_tree() {
    local repo=$1 rev=$2 cache="$work/opentie-$3" dest=$4
    shift 4
    if [ ! -e "$cache/.git" ]; then
        git clone -q --no-checkout "$@" "https://github.com/$repo.git" "$cache"
    fi
    mkdir -p "$dest"
    git -C "$cache" archive "$rev" | tar xf - -C "$dest"
}
source_tree asturur/opentie-mister 12e9a185ab3e9786311b2dd716150be70e648cd6 port "$d"
source_tree elyosh/OpenTIE 8b24fb9ea9a06fd5f5dc9a675d6287fd71ef1c11 engine "$d/engine"
source_tree elyosh/aeron 6187f38bb417ebbf1fcfc775eb67a5d4b34e6689 aeron "$d/engine/aeron"
source_tree elyosh/landru bbc73c360f7ccf97b87687c3201abab2af0b0fac landru "$d/engine/src/landru"
source_tree elyosh/imuse 09d3da46e004413635a58a8646fa01a27bc745b1 imuse "$d/engine/src/imuse"
source_tree libsdl-org/SDL a962f40bbba175e9716557a25d5d7965f134a3d3 sdl "$d/build/SDL" --depth 1 --branch release-3.4.0
cp -R "$work/runtime" "$d/build/runtime"
bash "$d/scripts/build.sh"

# Collection provides its own launcher entry and per-game shortcut.
out=$work/opentie-mister
mkdir -p "$out"
install -m 755 "$d/build/opentie/"{opentie,libtie_io.so} "$here/run.sh" "$out/"
install -m 644 "$d/build/opentie/"LICENSE* "$here/VERSION" "$out/"
cp -R "$d/build/opentie/resources" "$out/"

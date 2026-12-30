#!/bin/bash
# Isolate the ARM toolchain from the network and from any uncommitted upstream edits.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/versions.sh"
work=$(cd "$1" && pwd)
test -f "$work/runtime/lib/libSDL2.so" || { echo "Missing Pinedra runtime in $work" >&2; exit 1; }
d=$(mktemp -d "$work/openxw-build.XXXXXX")
trap 'rm -rf "$d"' EXIT
mkdir -p "$d/port" "$d/build"
cp "$here"/{*.c,*.h,*.cmake,CMakeLists.txt} "$d/port/"
export_source() {
    local repo=$1 rev=$2 name=$3 dest=$4
    shift 4
    local cache="$work/openxw-$name"
    if [ ! -d "$cache/.git" ]; then
        git clone -q --no-checkout "$@" "https://github.com/$repo.git" "$cache"
    fi
    mkdir -p "$dest"
    git -C "$cache" archive "$rev" | tar xf - -C "$dest"
}
x=$d/engine
export_source "$XW_REPO" "$XW_REV" engine "$x" --single-branch --branch main
export_source elyosh/Aeron "$AERON_REV" aeron "$x/aeron"
export_source elyosh/imuse "$IMUSE_REV" imuse "$x/src/imuse"
export_source elyosh/landru "$LANDRU_REV" landru "$x/src/landru"
export_source libsdl-org/SDL "$SDL_REV" sdl "$d/build/SDL" --depth 1 --branch release-3.4.0
bash "$here/compile.sh" "$d" "$work" collection
test -x "$work/openxw-mister/openxw"

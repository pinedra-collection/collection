#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${1:?Collection work directory}"
w=$(cd "$1" && pwd)

# ABA Games' library with its 16 games
repo=$w/crisp-src
lib=7c318dc87f1f6fb8cc03449613d8fdba73b380e9
if [[ ! -d $repo/.git ]]; then
    git clone -q --no-checkout --filter=blob:none --depth 1 https://github.com/abagames/crisp-game-lib-portable.git "$repo"
fi
git -C "$repo" cat-file -e "$lib^{commit}" 2>/dev/null ||
    git -C "$repo" fetch --filter=blob:none --depth 1 origin "$lib"
# sukoshi1507's port: the SDL2 program, the patch and eight more games
cache=$w/crisp-port
port=a01cffa4828d6f21b7c5c7ec5b1a412581a4d026
[[ -d $cache/.git ]] || git init -q "$cache"
git -C "$cache" cat-file -e "$port^{commit}" 2>/dev/null ||
    git -C "$cache" fetch -q --depth 1 https://github.com/sukoshi1507/aba-sdl2.git "$port"

tmp=$(mktemp -d "$w/crisp.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/src" "$tmp/port"
git -C "$repo" archive "$lib" src/lib src/games | tar -xf - -C "$tmp/src" --strip-components=1
git -C "$cache" archive "$port:crisp" | tar -xf - -C "$tmp/port"
sed -i 's/[[:space:]]*$//' "$tmp"/src/{lib,games}/*.[ch]
patch -s -d "$tmp/src" -p1 < "$tmp/port/crisp.patch"
cp "$tmp"/port/games/*.c "$tmp/src/games/"
cp "$tmp/port/"{common.h,save.h,crisp.c} "$tmp/src/"
out=$w/crisp-mister
mkdir -p "$out"
docker run --network none --rm -u "$(id -u):$(id -g)" -v "$w/runtime:/r:ro" -v "$tmp/src:/src" -w /src pinedra-arm sh -ec '
    arm-linux-gnueabihf-gcc -std=gnu11 -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -I. -Ilib -I/r/sdl2/include/SDL2 \
        crisp.c lib/*.c games/game[A-Z]*.c -L/r/lib -Wl,-rpath-link,/r/lib -lSDL2 -lm -s -o crisp
'
cp "$tmp/src/crisp" "$tmp/port/"{LICENSE.txt,LICENSE-games.txt} "$here/"{VERSION,run.sh,buttons.txt} "$out/"

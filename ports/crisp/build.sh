#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
w=$(cd "${1:?Collection work directory}" && pwd)
repo=$w/crisp-src
pin=7c318dc87f1f6fb8cc03449613d8fdba73b380e9
if [[ ! -d $repo/.git ]]; then
    git clone -q --no-checkout --filter=blob:none --depth 1 https://github.com/abagames/crisp-game-lib-portable.git "$repo"
fi
git -C "$repo" cat-file -e "$pin^{commit}" 2>/dev/null ||
    git -C "$repo" fetch --filter=blob:none --depth 1 origin "$pin"
tmp=$(mktemp -d "$w/crisp.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
git -C "$repo" archive "$pin" src/lib src/games | tar -xf - -C "$tmp" --strip-components=1
sed -i 's/[[:space:]]*$//' "$tmp"/{lib,games}/*.[ch]
patch -s -d "$tmp" -p1 < "$here/crisp.patch"
cp "$here"/games/*.c "$tmp/games/"
cp "$here/"{common.h,save.h,crisp.c} "$tmp/"
out=$w/crisp-mister
mkdir -p "$out"
docker run --network none --rm -u "$(id -u):$(id -g)" -v "$w/runtime:/r:ro" -v "$tmp:/src" -w /src pinedra-arm sh -ec '
    arm-linux-gnueabihf-gcc -std=gnu11 -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -I. -Ilib -I/r/sdl2/include/SDL2 \
        crisp.c lib/*.c games/game[A-Z]*.c -L/r/lib -Wl,-rpath-link,/r/lib -lSDL2 -lm -s -o crisp
'
cp "$tmp/crisp" "$here/"{LICENSE.txt,LICENSE-games.txt,VERSION,run.sh,buttons.txt} "$out/"

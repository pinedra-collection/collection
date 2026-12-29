#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "${1:?path to crisp-game-lib-portable checkout}" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
git -C "$repo" archive 7c318dc87f1f6fb8cc03449613d8fdba73b380e9 src/lib src/games | tar -xf - --strip-components=1
sed -i 's/[[:space:]]*$//' {lib,games}/*.[ch]
patch -s -p1 < "$here/crisp.patch"
cp "$here"/games/*.c games/
cp "$here"/{crisp.c,common.h,save.h,check.c} .
# Include the engine in check.c to inspect menu and score state.
clang -std=gnu11 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -I. -Ilib \
    check.c lib/{menu,menuGameList,particle,random,sound,textPattern,vector}.c games/game[A-Z]*.c \
    $(pkg-config --cflags --libs sdl2) -lm -o check
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy PND_VSYNC=0 ./check
if [[ -n ${CRISP_CAPTURES:-} ]]; then
    cp *.bmp "$CRISP_CAPTURES/"
fi

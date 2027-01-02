#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
w=$(cd "$1" && pwd)
out="$w/petitgames-mister"
mkdir -p "$out"
pin=d2f15feb9e2965e141618ac0973fd1daa1b8c139
repo=https://github.com/sukoshi1507/aba-sdl2.git
cache="$w/petitgames-src"
[ -d "$cache/.git" ] || git init -q "$cache"
git -C "$cache" cat-file -e "$pin^{commit}" 2>/dev/null || git -C "$cache" fetch -q --depth 1 "$repo" "$pin"
src=$(mktemp -d "$w/petitgames.XXXXXX")
trap 'rm -rf "$src"' EXIT
git -C "$cache" archive "$pin:petitgames" | tar -xf - -C "$src"
docker run --network none --rm -u "$(id -u):$(id -g)" -v "$src:/src:ro" -v "$w/runtime:/r:ro" -v "$out:/out" pinedra-arm \
    arm-linux-gnueabihf-g++ -std=c++17 -O3 -Wall -Wextra -Werror -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard \
    -static-libstdc++ -static-libgcc -I/r/include -I/r/sdl2/include/SDL2 /src/main.cpp \
    -L/r/lib -Wl,-rpath-link,/r/lib -lSDL2 -lm -s -o /out/petitgames
cp "$here/"{sinecircus.sh,maztic.sh,skizone.sh,darumatron.sh,run.sh,LICENSE.txt,LICENSE-libstdc++.txt,VERSION,buttons.txt} "$out/"

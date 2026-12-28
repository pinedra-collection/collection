#!/bin/bash
# build.sh - Noiz2sa (Kenta Cho, ABA Games, 2002) for the MiSTer, drawing with the Pinedra GPU through the ports'
# runtime. Builds in the pinedra-arm docker image (the build container), after the runtime has been put into the same
# WORKDIR:
#
#     ports/noiz2sa/build.sh WORKDIR
#
# The game is ledyba's SDL2 version (github.com/ledyba/noiz2sa) with noiz2sa-pinedra.patch: the changes README.md
# lists. The sources of libBulletML, which reads the bullet patterns, are in it.
#
# Out: WORKDIR/noiz2sa-mister/ with the program, run.sh, VERSION and the licences. The game's pictures, music, sounds
# and bullet patterns come from the port's release: Pinedra Collection downloads them into the game's data folder
# (install.c's DEMOS).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libSDL2.so" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

# checkout FOLDER URL COMMIT
checkout() {
    [ -d "$W/$1/.git" ] || git init -q "$W/$1"
    git -C "$W/$1" config core.autocrlf false
    git -C "$W/$1" cat-file -e "$3^{commit}" 2> /dev/null || git -C "$W/$1" fetch -q --depth 1 "$2" "$3"
    git -C "$W/$1" checkout -q -f "$3"
    git -C "$W/$1" clean -q -f -d -x
}
checkout noiz2sa-src https://github.com/ledyba/noiz2sa.git 15a739226b3a3bda2639d99ce61b5f69afd9f178
git -C "$W/noiz2sa-src" apply --whitespace=nowarn "$HERE/noiz2sa-pinedra.patch"

rm -rf "$W/noiz2sa-obj"
docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -v "$HERE:/port:ro" -w /w pinedra-arm bash -ec '
make -j"$(nproc)" -f /port/Makefile SRC=/w/noiz2sa-src OUT=/w/noiz2sa-obj \
    CC=arm-linux-gnueabihf-gcc CXX=arm-linux-gnueabihf-g++ ARCH="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard" \
    SDL_CFLAGS="-I/w/runtime/sdl2/include -I/w/runtime/sdl2/include/SDL2" SDL_LIBS="-lSDL2_mixer -lSDL2" \
    LDFLAGS="-L/w/runtime/lib -Wl,-rpath-link,/w/runtime/lib -static-libstdc++ -static-libgcc"
arm-linux-gnueabihf-strip noiz2sa-obj/noiz2sa
'

O=$W/noiz2sa-mister
rm -rf "$O" && mkdir -p "$O"
cp "$W/noiz2sa-obj/noiz2sa" "$HERE/run.sh" "$HERE/VERSION" "$HERE/LICENSE-Noiz2sa.txt" "$HERE/LICENSES-libraries.txt" "$O/"
chmod +x "$O/run.sh" "$O/noiz2sa"
echo "$O: $(du -sh "$O" | cut -f1)"

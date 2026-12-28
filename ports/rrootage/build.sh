#!/bin/bash
# build.sh - rRootage (Kenta Cho, ABA Games, 2003) for the MiSTer, drawing with the Pinedra GPU through the ports'
# runtime. Builds in the pinedra-arm docker image (the build container), after the runtime has been put into the
# same WORKDIR:
#
#     ports/rrootage/build.sh WORKDIR
#
# The game is its author's source (github.com/abagames/rrootage) with rrootage-pinedra.patch: SDL 1.2 to SDL2, and
# the few fixes README.md lists. libBulletML, which reads the bullet patterns, is only a Windows binary there. Its
# sources, with the same headers, come from github.com/senquack/rRootage-for-Handhelds.
#
# Out: WORKDIR/rrootage-mister/ with the program, run.sh, VERSION and the licences. The game's pictures, sounds and
# bullet patterns come from the port's release: Pinedra Collection downloads them into the game's data folder
# (install.c's DEMOS).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libSDL2.so" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }
GAME=1a4e316f0791b16492597f502426352bcacd1f89       # rrootage
BULLETML=8aae63384ea89a0dfbfb4b71dc2a148ac13279cc   # rRootage-for-Handhelds, for bulletml-orig_with_double_math/

# checkout FOLDER URL COMMIT
checkout() {
    [ -d "$W/$1/.git" ] || git init -q "$W/$1"
    git -C "$W/$1" config core.autocrlf false
    git -C "$W/$1" cat-file -e "$3^{commit}" 2> /dev/null || git -C "$W/$1" fetch -q --depth 1 "$2" "$3"
    git -C "$W/$1" checkout -q -f "$3"
}
checkout rrootage https://github.com/abagames/rrootage.git "$GAME"
checkout rrootage-bulletml https://github.com/senquack/rRootage-for-Handhelds.git "$BULLETML"
git -C "$W/rrootage" apply --whitespace=nowarn "$HERE/rrootage-pinedra.patch"

rm -rf "$W/rrootage-obj"
docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -v "$HERE:/port:ro" -w /w pinedra-arm bash -e -c '
make -j"$(nproc)" -f /port/Makefile SRC=/w/rrootage BML=/w/rrootage-bulletml/bulletml-orig_with_double_math \
    OUT=/w/rrootage-obj CC=arm-linux-gnueabihf-gcc CXX=arm-linux-gnueabihf-g++ \
    ARCH="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard" \
    SDL_CFLAGS="-I/w/runtime/sdl2/include -I/w/runtime/sdl2/include/SDL2" SDL_LIBS="-lSDL2_mixer -lSDL2" \
    LDFLAGS="-L/w/runtime/lib -Wl,-rpath-link,/w/runtime/lib -static-libstdc++ -static-libgcc"
arm-linux-gnueabihf-strip rrootage-obj/rrootage
'

O=$W/rrootage-mister
rm -rf "$O" && mkdir -p "$O"
cp "$W/rrootage-obj/rrootage" "$HERE/run.sh" "$HERE/VERSION" "$HERE/LICENSE-rRootage.txt" "$HERE/LICENSES-libraries.txt" "$O/"
chmod +x "$O/run.sh" "$O/rrootage"
echo "$O: $(du -sh "$O" | cut -f1)"

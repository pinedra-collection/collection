#!/bin/bash
# build.sh - Tyrian through OpenTyrian for the MiSTer, drawing with the Pinedra GPU through the ports'
# runtime. Builds in the pinedra-arm docker image (the build container), on the build server, after
# the runtime has been built in the same WORKDIR:
#
#     ports/tyrian/build.sh WORKDIR
#
# The engine is OpenTyrian (github.com/opentyrian/opentyrian, GPL-2.0) at commit 26e40a2: a port of
# Eclipse Software's 1995 DOS shooter to SDL2, which plays the freeware release's files (Tyrian 2.1)
# and Tyrian 2000's. It draws the game's 320 x 200 picture in software and hands it to SDL2's
# renderer as a texture each frame, which SDL2's OpenGL renderer draws with the Pinedra driver. Built
# without its network play (SDL2_net), against the runtime's SDL2. The patch
# (opentyrian-pinedra.patch): TYRIAN_INERTIA=0 takes the inertia out of the ship's own movement
# (Pinedra Collection's Ship inertia: Off), the game's pushes and its demos as they were.
#
# tyrian-music.c: the game's music for Pinedra Collection's Music Player, OpenTyrian's own player and OPL
# emulator (lds_play.c, opl.c) in a program of their own, built from the same checkout.
#
# Out: WORKDIR/tyrian-mister/ with run.sh, opentyrian and tyrian-music. The game's files (the freeware,
# which Pinedra Collection downloads) go into the game's data folder on the device.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libSDL2.so" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

[ -d "$W/opentyrian" ] || git clone -q --filter=blob:none https://github.com/opentyrian/opentyrian.git "$W/opentyrian"
(cd "$W/opentyrian" && git checkout -q -- . && git checkout -q 26e40a2 && git apply "$HERE/opentyrian-pinedra.patch")
cp "$HERE/tyrian-music.c" "$W/opentyrian/tyrian-music.c"

docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w /w/opentyrian pinedra-arm bash -e -c '
make clean > /dev/null 2>&1 || true
export PKG_CONFIG_LIBDIR=/w/runtime/sdl2/lib/pkgconfig    # for the Makefile'"'"'s pkg-config: not as a make variable
make -j32 CC=arm-linux-gnueabihf-gcc WITH_NETWORK=false \
    CFLAGS="-O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -pedantic -Wall -Wextra -Wno-missing-field-initializers" \
    LDFLAGS="-L/w/runtime/lib -Wl,-rpath-link,/w/runtime/lib" > build-arm.log 2>&1 || { grep -E "error|undefined" build-arm.log | head -30; exit 1; }
arm-linux-gnueabihf-strip -o opentyrian.stripped opentyrian
arm-linux-gnueabihf-gcc -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -Wall -Wextra -Wno-missing-field-initializers \
    -Isrc -I/w/runtime/sdl2/include/SDL2 -o tyrian-music tyrian-music.c src/lds_play.c src/opl.c src/memreader.c \
    src/musmast.c -Wl,--wrap=adlib_write -lm > build-music.log 2>&1 || { grep -E "error|undefined" build-music.log | head -30; exit 1; }
arm-linux-gnueabihf-strip tyrian-music
'

rm -rf "$W/tyrian-mister" && mkdir -p "$W/tyrian-mister"
cp "$W/opentyrian/opentyrian.stripped" "$W/tyrian-mister/opentyrian"
cp "$W/opentyrian/tyrian-music" "$W/tyrian-mister/tyrian-music"
cp "$HERE/run.sh" "$HERE/VERSION" "$W/tyrian-mister/"
chmod +x "$W/tyrian-mister/run.sh" "$W/tyrian-mister/opentyrian" "$W/tyrian-mister/tyrian-music"
echo "$W/tyrian-mister: $(du -sh "$W/tyrian-mister" | cut -f1)"

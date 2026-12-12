#!/bin/bash
# build.sh - Voodoo Lights (Sérgio Duarte's 3dfx Glide screensaver of 1997, its sources as he released
# them, without a licence) for the MiSTer, drawing with the Pinedra GPU through the ports' runtime: Glide
# from the folder's shim (glide.h, glide_common.c) over SDL2 and OpenGL 1.x (glide_gl.c), the program's
# loop from the folder's win.c in place of the original's Win32 one. Builds in the pinedra-arm docker
# image (the build container), on the build server, after the runtime has been built in the same WORKDIR:
#
#     ports/voodoo-lights/build.sh WORKDIR
#
# The sources from discmaster.textfiles.com's copy of the CD "The Best of Down Under Games" (1997), each
# file checked by the SHA-256 sources.sha256 pins, their line ends made Unix's (the bytes otherwise as
# they are: ISO-8859-1, as the patch's), with voodoo-lights-pinedra.patch: the includes and declarations
# gcc needs that MSVC 4 did without, no windows.h, a step of 40 ms (the original's 25 frames a second),
# the textures' folder from VoodooLights_Texture_Path by getenv, and the original's memory bugs fixed (a
# palette loop past its array, a loop and a clipper's list one past theirs, an uninitialised pointer and
# texture coordinates, a texture buffer never freed).
# Out: WORKDIR/voodoo-lights-mister/ with run.sh, VERSION and voodoo-lights: the program alone; its five
# textures Pinedra Collection's Get the game downloads from discmaster.textfiles.com into its data folder.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libGL.so.1" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

# the sources, one file each (the archive serves no folder as one file), kept in WORKDIR between builds
URL="https://discmaster.textfiles.com/file/11081/The%20Best%20of%20Down%20Under%20Games.iso/3dfx%20Screen%20Savers/VoodooLights/Sources"
mkdir -p "$W/voodoo-lights-orig"
grep -v '^#' "$HERE/sources.sha256" | while read -r sum name; do
    [ -f "$W/voodoo-lights-orig/$name" ] || curl -fsSL -m 300 -o "$W/voodoo-lights-orig/$name" "$URL/$name"
    echo "$sum  $W/voodoo-lights-orig/$name" | sha256sum -c --quiet
done
rm -rf "$W/voodoo-lights-src"
mkdir -p "$W/voodoo-lights-src"
grep -v '^#' "$HERE/sources.sha256" | while read -r sum name; do
    sed 's/\r$//' "$W/voodoo-lights-orig/$name" > "$W/voodoo-lights-src/$name"
done
(cd "$W/voodoo-lights-src" && patch -s -p1 < "$HERE/voodoo-lights-pinedra.patch")

docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -v "$REPO:/repo:ro" -w /w/voodoo-lights-src pinedra-arm bash -e -c '
ARCH="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard"
F="-std=gnu11 -O2 -fno-strict-aliasing"
INC="-I/repo/ports/voodoo-lights -I/w/voodoo-lights-src -I/w/runtime/sdl2/include"
# the original code with -w (its leftovers: unused variables and parameters), the shim with warnings on
for f in main hw cam clip mat rgb tex cell cell_util cell_tp1 cell_tp2 cell_tp3 cell_tp4 cell_tp5 cell_tp6 \
    cell_tp7 cell_tp8 cell_tp9 cell_tp10; do
    arm-linux-gnueabihf-gcc $F -w $ARCH $INC -c -o $f.o $f.c
done
for f in win glide_common glide_gl; do
    arm-linux-gnueabihf-gcc $F -Wall $ARCH $INC -c -o $f.o /repo/ports/voodoo-lights/$f.c
done
arm-linux-gnueabihf-gcc $ARCH -o voodoo-lights *.o -L/w/runtime/lib -lSDL2 -lGL -lm
arm-linux-gnueabihf-strip voodoo-lights
rm -rf /w/voodoo-lights-mister
mkdir -p /w/voodoo-lights-mister
cp voodoo-lights /w/voodoo-lights-mister/
'
cp "$HERE/run.sh" "$HERE/VERSION" "$W/voodoo-lights-mister/"
ls -la "$W/voodoo-lights-mister"

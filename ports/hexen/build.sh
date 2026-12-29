#!/bin/bash
# build.sh - Hexen and Heretic through dsda-doom for the MiSTer, drawing with the Pinedra GPU
# through the ports' runtime. Builds in the pinedra-arm docker image (the build container), on the
# build server, after the runtime has been built in the same WORKDIR:
#
#     ports/hexen/build.sh WORKDIR
#
# The engine is dsda-doom 0.25.6 (github.com/kraflab/dsda-doom, tag v0.25.6, 2023-01-15; GPL 2 or
# later), PrBoom+'s successor, which plays Raven's two games beside Doom. 0.25.6 is the last
# version whose OpenGL renderer draws without shaders: from 0.26 on the fixed-function light modes
# are gone, and the engine ends at its start with "Insufficient support for shader objects". Here
# its "glboom" light mode is what it falls back to by itself. It is the same line of code as the
# Doom port's PrBoom+ 2.6.66 (ports/doom), and the build is that one's: the tool that packs the
# engine's own dsda-doom.wad for the build machine first, then the engine for the ARM, with SDL2,
# SDL2_image and SDL2_mixer of the runtime, without zlib, libmad, FluidSynth, DUMB, vorbisfile and
# PortMidi; GLU is the runtime's. The music is the engine's own OPL2 synthesizer, the one player
# of its list that is always built in, with the instruments of the game's own data file (GENMIDI,
# in hexen.wad and heretic.wad); SDL2_mixer gets only what no player of the list takes.
#
# oplmus (oplmus.c) is the engine's OPL player alone, built from the same files: Pinedra Collection's
# music player plays Heretic's and Hexen's music through it, as the games do.
#
# Out: WORKDIR/hexen-mister/ with the start scripts, dsda-doom, dsda-doom.wad and oplmus. The game data
# (hexen.wad, hexdd.wad, heretic.wad or the shareware's heretic1.wad) go next to it on the device.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libGL.so.1" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

[ -d "$W/dsda-doom" ] || git clone -q --filter=blob:none https://github.com/kraflab/dsda-doom.git "$W/dsda-doom"
(cd "$W/dsda-doom" && git checkout -q -- . && git checkout -q v0.25.6)
[ ! -f "$HERE/dsda-doom-pinedra.patch" ] || (cd "$W/dsda-doom" && git apply "$HERE/dsda-doom-pinedra.patch")

docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -v "$HERE:/port:ro" -w /w/dsda-doom/prboom2 pinedra-arm bash -e -c '
OFF="-DWITH_ZLIB=OFF -DWITH_MAD=OFF -DWITH_FLUIDSYNTH=OFF -DWITH_DUMB=OFF -DWITH_VORBISFILE=OFF -DWITH_PORTMIDI=OFF"
# the build machine: the tool that packs dsda-doom.wad, compiled by hand (a native build by CMake
# asks for SDL2 on the build machine as well) and handed to the ARM build as the file of imported
# programs
rm -rf build-native build-arm
mkdir -p build-native
: > build-native/config.h
gcc -O1 -Ibuild-native -Idata -o build-native/rdatawad data/rd_main.c data/rd_util.c data/rd_output.c data/rd_sound.c \
    data/rd_palette.c data/rd_graphic.c
printf "add_executable(rdatawad IMPORTED)\nset_property(TARGET rdatawad PROPERTY IMPORTED_LOCATION /w/dsda-doom/prboom2/build-native/rdatawad)\n" \
    > build-native/ImportExecutables.cmake
# the ARM
A="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard"
S=/w/runtime/sdl2
cmake -S . -B build-arm -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=arm \
    -DCMAKE_C_COMPILER=arm-linux-gnueabihf-gcc -DCMAKE_CXX_COMPILER=arm-linux-gnueabihf-g++ \
    -DCMAKE_C_FLAGS="$A" -DCMAKE_CXX_FLAGS="$A" -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
    -DIMPORT_EXECUTABLES=/w/dsda-doom/prboom2/build-native/ImportExecutables.cmake \
    -DSDL2_INCLUDE_DIR=$S/include/SDL2 -DSDL2_LIBRARY=/w/runtime/lib/libSDL2.so -DSDL2_MAIN_LIBRARY=$S/lib/libSDL2main.a \
    -DSDL2_IMAGE_INCLUDE_DIR=$S/include/SDL2 -DSDL2_IMAGE_LIBRARY=/w/runtime/lib/libSDL2_image.so \
    -DSDL2_MIXER_INCLUDE_DIR=$S/include/SDL2 -DSDL2_MIXER_LIBRARY=/w/runtime/lib/libSDL2_mixer.so \
    -DOPENGL_INCLUDE_DIR=/usr/include -DOPENGL_gl_LIBRARY=/w/runtime/lib/libGL.so \
    -DOPENGL_opengl_LIBRARY=/w/runtime/lib/libGL.so -DOPENGL_glx_LIBRARY=/w/runtime/lib/libGL.so \
    -DOPENGL_glu_LIBRARY=/w/runtime/lib/libGLU.so \
    -DCMAKE_EXE_LINKER_FLAGS="-Wl,-rpath-link,/w/runtime/lib" $OFF > build-arm.cmake.log 2>&1 || { tail -30 build-arm.cmake.log; exit 1; }
cmake --build build-arm -j32 > build-arm.make.log 2>&1 || { grep -E "error|undefined" build-arm.make.log | head -30; exit 1; }
arm-linux-gnueabihf-strip -o build-arm/dsda-doom.stripped build-arm/dsda-doom
# oplmus (oplmus.c): the OPL music player of the engine as a program of its own, for the music
# player of Pinedra Collection
arm-linux-gnueabihf-gcc -O2 $A -w -DHAVE_CONFIG_H -Ibuild-arm -Isrc -Isrc/MUSIC -I$S/include/SDL2 -o build-arm/oplmus \
    /port/oplmus.c src/MUSIC/opl.c src/MUSIC/opl_queue.c src/MUSIC/dbopl.c src/MUSIC/midifile.c src/mus2mid.c \
    src/memio.c -lm
arm-linux-gnueabihf-strip build-arm/oplmus
'

rm -rf "$W/hexen-mister" && mkdir -p "$W/hexen-mister"
cp "$W/dsda-doom/prboom2/build-arm/dsda-doom.stripped" "$W/hexen-mister/dsda-doom"
cp "$W/dsda-doom/prboom2/build-arm/oplmus" "$W/hexen-mister/oplmus"
cp "$W/dsda-doom/prboom2/build-arm/dsda-doom.wad" "$HERE"/{run,deathkings,heretic}.sh "$HERE/VERSION" "$W/hexen-mister/"
cp "$W/dsda-doom/prboom2/COPYING" "$W/hexen-mister/LICENSE-dsda-doom.txt"
ls -la "$W/hexen-mister"

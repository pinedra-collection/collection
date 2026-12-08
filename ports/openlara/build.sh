#!/bin/bash
# build.sh - Tomb Raider through OpenLara for the MiSTer, drawing with the Pinedra GPU through the
# ports' runtime. Builds in the pinedra-arm docker image (the build container), on the build server,
# after the runtime has been built in the same WORKDIR:
#
#     ports/openlara/build.sh WORKDIR
#
# OpenLara's SDL2 platform with desktop OpenGL and its fixed-function path (FFP: matrices, client
# arrays, GL lighting; its shaders need more than Pinedra's GL ES 1.1 class), SDL2 and libGL.so.1
# the runtime's, sound and the gamepad through SDL. openlara-pinedra.patch: the texture pages
# filtered (the path made them nearest for the software and PSP renderers), mipmap filters only
# with glGenerateMipmap (a GL 1.x driver has none), -s WxH for the window's size. Port 0.1.1: the
# gamepads' slots by SDL's instance ID (a wireless pad going idle ended the game with a
# segmentation fault: the platform code kept slots by device index and handed SDL stale pointers).
#
# Out: WORKDIR/openlara-mister/ with run.sh and OpenLara. The game data (DATA/, FMV/) go next to it
# on the device.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libGL.so.1" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

PATCHES=(
    openlara-pinedra.patch
    openlara-fixed-function.patch
    openlara-controller-hotplug.patch
    openlara-room-mipmaps.patch
    openlara-caves-ridge.patch
    openlara-lara-hair.patch
    openlara-crystal-mesh.patch
    openlara-lightning-flash.patch
    openlara-damocles.patch
    openlara-render-scene.patch
    openlara-campaign-audit.patch
    openlara-water-effects.patch
    openlara-enemy-navigation.patch
    openlara-shadow-dither.patch
    openlara-model-guard-range-safety.patch
    openlara-npc-followup.patch
    openlara-shimmy.patch
    openlara-glyph-texel-centers.patch
    openlara-lara-room-ambient.patch
    openlara-static-baked-shading.patch
    openlara-tr1-pc-room-surface-levels.patch
    openlara-pc-ambience.patch
)

[ -d "$W/OpenLara" ] || git clone -q https://github.com/XProger/OpenLara.git "$W/OpenLara"
(
    cd "$W/OpenLara"
    # Unwind in reverse order so patches can remove any files they added.
    for ((i = ${#PATCHES[@]} - 1; i >= 0; --i)); do
        patch="$HERE/${PATCHES[i]}"
        if git apply --reverse --check "$patch" 2>/dev/null; then
            git apply --reverse --whitespace=nowarn "$patch"
        fi
    done
    git checkout -q -- .
    git checkout -q 3b268ca4bf986c380f44a26ffd9218bf6d376249
    for patch in "${PATCHES[@]}"; do
        git apply "$HERE/$patch"
    done
)
docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w /w/OpenLara/src/platform/sdl2 pinedra-arm bash -e -c '
arm-linux-gnueabihf-g++ -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -O2 -std=c++11 -fno-exceptions -fno-rtti \
    -ffunction-sections -fdata-sections -Wl,--gc-sections -DNDEBUG -D__SDL2__ -D_SDL2_OPENGL -DFFP \
    -I/w/runtime/sdl2/include -I/w/runtime/sdl2/include/SDL2 -D_REENTRANT -I../../ \
    main.cpp ../../libs/stb_vorbis/stb_vorbis.c ../../libs/minimp3/minimp3.cpp ../../libs/tinf/tinflate.c \
    -o OpenLara -L/w/runtime/lib -lSDL2 -lGL -lm -lpthread
arm-linux-gnueabihf-strip OpenLara
'

rm -rf "$W/openlara-mister" && mkdir -p "$W/openlara-mister"
cp "$W/OpenLara/src/platform/sdl2/OpenLara" "$HERE/run.sh" "$HERE/VERSION" "$W/openlara-mister/"
ls -la "$W/openlara-mister"

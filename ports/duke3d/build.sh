#!/bin/bash
# build.sh - Duke Nukem 3D through EDuke32 for the MiSTer, drawing with the Pinedra GPU through the
# ports' runtime. Builds in the pinedra-arm docker image (the build container), on the build server,
# after the runtime has been built in the same WORKDIR:
#
#     ports/duke3d/build.sh WORKDIR
#
# The engine is EDuke32 at revision d4bf1af2 (2018-02-15): the last whose OpenGL renderer, Polymost,
# is fixed-function OpenGL 1.x (vertex buffers came the day after, shaders on 2018-03-21). Without
# Polymer (OpenGL 2), Lua, libvpx, FLAC, the start window and the assembler (x86); SDL2 and
# SDL2_mixer the runtime's.
# eduke32-pinedra.patch: libvorbis linked statically (the MiSTer has none), no FLAC (glRecti, glTexCoord2i,
# glRasterPos4i, gluProject and gluUnProject, which the engine refuses OpenGL without, are the
# driver's since 0.5.4 and the runtime's GLU's);
# the gamepad's defaults the MiSTer gamepad's and its Start the menu (the engine knows only Escape); a demo played for its
# times (-d FILE:N, N frames a game tick) shows every frame (the engine drew them without showing
# them: nothing a GPU can be measured by); the music: a song's size set before it is played (the
# engine handed SDL_mixer no bytes), TIMIDITY_CFG in place of the system's files (the instruments:
# the runtime's).
#
# Out: WORKDIR/duke3d-mister/ with run.sh, eduke32 and the port's first configuration (pinedra.cfg,
# pinedra_settings.cfg). The game data (DUKE3D.GRP, the shareware's
# or the full game's) go next to it on the device.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libGL.so.1" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

# eduke32 at its pinned commit: from its own server, else from a GitHub repository that holds the same history
# (the commit's hash makes it the same source wherever it comes from; voidpoint.io does not always answer)
EDUKE32_PIN=d4bf1af2
if [ ! -d "$W/eduke32" ]; then
    for u in https://voidpoint.io/terminx/eduke32.git https://github.com/ItsDanik/eduke32.git \
             https://github.com/NBlood/NBlood.git; do
        if git -c http.lowSpeedLimit=1000 -c http.lowSpeedTime=60 clone -q --filter=blob:none "$u" "$W/eduke32" &&
            git -C "$W/eduke32" cat-file -e "$EDUKE32_PIN^{commit}" 2> /dev/null; then
            echo "eduke32 from $u"
            break
        fi
        rm -rf "$W/eduke32"
    done
    [ -d "$W/eduke32" ] || { echo "eduke32 not to be had: none of its repositories answered"; exit 1; }
fi
(cd "$W/eduke32" && git checkout -q -- . && git checkout -q "$EDUKE32_PIN" && git apply "$HERE/eduke32-pinedra.patch")

docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w /w/eduke32 pinedra-arm bash -e -c '
make -s clean
make -s -j32 eduke32 CROSS=arm-linux-gnueabihf- ARCH=arm PKG_CONFIG=arm-linux-gnueabihf-pkg-config \
    SDLCONFIG=/w/runtime/sdl2/bin/sdl2-config RELEASE=1 LTO=0 \
    USE_LIBVPX=0 HAVE_GTK2=0 HAVE_FLAC=0 POLYMER=0 LUNATIC=0 NOASM=1 STARTUP_WINDOW=0 \
    OPTOPT="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard" LIBDIRS=-L/w/runtime/lib
'

rm -rf "$W/duke3d-mister" && mkdir -p "$W/duke3d-mister"
cp "$W/eduke32/eduke32" "$HERE/run.sh" "$HERE/pinedra.cfg" "$HERE/pinedra_settings.cfg" "$HERE/VERSION" "$W/duke3d-mister/"
ls -la "$W/duke3d-mister"

#!/bin/bash
# build.sh - Gunroar (Kenta Cho, ABA Games, 2005) for the MiSTer, drawing with the Pinedra GPU through the ports'
# runtime. Builds in the pinedra-arm docker image (the build container), with the D compiler added to it, after the
# runtime has been put into the same WORKDIR:
#
#     ports/gunroar/build.sh WORKDIR
#
# The game is M-HT's version for D 2 and SDL2 (github.com/M-HT/gunroar) with gunroar-pinedra.patch: the changes
# README.md lists. All of it is built with gdc 10, the D compiler of the image's Debian release.
#
# Out: WORKDIR/gunroar-mister/ with the program, run.sh, VERSION and the licences. The game's picture, music and
# sounds come from the port's release: Pinedra Collection downloads them into the game's data folder (install.c's
# DEMOS).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libSDL2.so" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }
# pinedra-arm with the D compiler (always asked for: docker keeps it until pinedra-arm changes)
docker build -q -t pinedra-arm-d - << 'EOF'
FROM pinedra-arm
RUN apt-get -o Acquire::Check-Valid-Until=false update -qq && apt-get install -y -qq --no-install-recommends gdc-10-arm-linux-gnueabihf && rm -rf /var/lib/apt/lists/*
EOF

# checkout FOLDER URL COMMIT
checkout() {
    [ -d "$W/$1/.git" ] || git init -q "$W/$1"
    git -C "$W/$1" config core.autocrlf false
    git -C "$W/$1" cat-file -e "$3^{commit}" 2> /dev/null || git -C "$W/$1" fetch -q --depth 1 "$2" "$3"
    git -C "$W/$1" checkout -q -f "$3"
    git -C "$W/$1" clean -q -f -d -x
}
checkout gunroar-src https://github.com/M-HT/gunroar.git e96376285c2d733a878ae9d2134a4e5080d3e973
git -C "$W/gunroar-src" apply --whitespace=nowarn "$HERE/gunroar-pinedra.patch"

rm -rf "$W/gunroar-obj" && mkdir "$W/gunroar-obj"
docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w /w/gunroar-src/sources pinedra-arm-d bash -euo pipefail -c '
ARCH="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard" O=/w/gunroar-obj
export FLAGS="-O2 -frelease -fdata-sections -ffunction-sections -fno-section-anchors $ARCH -Iimport -Isrc -fversion=BindSDL_Static -fversion=SDL_201 -fversion=SDL_Mixer_202"
find import src -name "*.d" | xargs -P "$(nproc)" -I{} sh -c "arm-linux-gnueabihf-gdc-10 \$FLAGS -c -o $O/\$(echo {} | tr / _).o {}"
arm-linux-gnueabihf-gdc-10 $ARCH -o $O/gunroar $O/*.o -Wl,--gc-sections -static-libphobos -static-libgcc \
    -L/w/runtime/lib -Wl,-rpath-link,/w/runtime/lib -lGLU -lGL -lSDL2_mixer -lSDL2
arm-linux-gnueabihf-strip $O/gunroar
'

O=$W/gunroar-mister
rm -rf "$O" && mkdir -p "$O"
cp "$W/gunroar-obj/gunroar" "$HERE/run.sh" "$HERE/VERSION" "$HERE/LICENSE-Gunroar.txt" "$HERE/LICENSES-libraries.txt" "$O/"
chmod +x "$O/run.sh" "$O/gunroar"
echo "$O: $(du -sh "$O" | cut -f1)"

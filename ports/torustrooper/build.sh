#!/bin/bash
# build.sh - Torus Trooper (Kenta Cho, ABA Games, 2004) for the MiSTer, drawing with the Pinedra GPU through the
# ports' runtime. Builds in the pinedra-arm docker image (the build container), with the D compiler added to it, after
# the runtime has been put into the same WORKDIR:
#
#     ports/torustrooper/build.sh WORKDIR
#
# The game is M-HT's version for D 2 and SDL2 (github.com/M-HT/torus_trooper) with torustrooper-pinedra.patch: the
# changes README.md lists. libBulletML, which reads the bullet patterns, is not in it: its sources come from
# github.com/ledyba/noiz2sa, and bulletml_d.cpp has the C functions through which the game, in D, uses it. All of it
# is built with gdc 10, the D compiler of the image's Debian release.
#
# Out: WORKDIR/torustrooper-mister/ with the program, run.sh, VERSION and the licences. The game's picture, music,
# sounds and bullet patterns come from the port's release: Pinedra Collection downloads them into the game's data
# folder (install.c's DEMOS).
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
checkout torustrooper-src https://github.com/M-HT/torus_trooper.git 39269318886571f0603d19482431630612add9cd
checkout torustrooper-bulletml https://github.com/ledyba/noiz2sa.git 15a739226b3a3bda2639d99ce61b5f69afd9f178
cp "$HERE/bulletml_d.cpp" "$W/torustrooper-bulletml/"
git -C "$W/torustrooper-src" apply --whitespace=nowarn "$HERE/torustrooper-pinedra.patch"

rm -rf "$W/torustrooper-obj" && mkdir "$W/torustrooper-obj"
docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w /w/torustrooper-src/sources pinedra-arm-d bash -euo pipefail -c '
ARCH="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard" O=/w/torustrooper-obj
export FLAGS="-O2 -frelease -fdata-sections -ffunction-sections -fno-section-anchors $ARCH -Iimport -Isrc -fversion=BindSDL_Static -fversion=SDL_201 -fversion=SDL_Mixer_202"
find import src -name "*.d" | xargs -P "$(nproc)" -I{} sh -c "arm-linux-gnueabihf-gdc-10 \$FLAGS -c -o $O/\$(echo {} | tr / _).o {}"
B=/w/torustrooper-bulletml/src/bulletml
for f in /w/torustrooper-bulletml/bulletml_d.cpp $B/bulletmlparser-tinyxml.cpp $B/bulletmlparser.cpp $B/bulletmltree.cpp $B/calc.cpp \
    $B/formula-variables.cpp $B/bulletmlrunner.cpp $B/bulletmlrunnerimpl.cpp $B/tinyxml/tinyxml.cpp $B/tinyxml/tinyxmlparser.cpp \
    $B/tinyxml/tinyxmlerror.cpp; do
    arm-linux-gnueabihf-g++ -O2 $ARCH -fsigned-char -w -std=gnu++98 -include cstring -include cstdlib -include cstdio \
        -I$B -c -o $O/xx_$(basename $f .cpp).o $f
done
arm-linux-gnueabihf-gdc-10 $ARCH -o $O/torustrooper $O/*.o -Wl,--gc-sections -static-libphobos -static-libgcc \
    -L/w/runtime/lib -Wl,-rpath-link,/w/runtime/lib -lGLU -lGL -lSDL2_mixer -lSDL2 "$(arm-linux-gnueabihf-g++ -print-file-name=libstdc++.a)"
arm-linux-gnueabihf-strip $O/torustrooper
'

O=$W/torustrooper-mister
rm -rf "$O" && mkdir -p "$O"
cp "$W/torustrooper-obj/torustrooper" "$HERE/run.sh" "$HERE/VERSION" "$HERE/LICENSE-Torus-Trooper.txt" "$HERE/LICENSES-libraries.txt" "$O/"
chmod +x "$O/run.sh" "$O/torustrooper"
echo "$O: $(du -sh "$O" | cut -f1)"

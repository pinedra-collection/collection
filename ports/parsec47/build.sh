#!/bin/bash
# build.sh - PARSEC47 (Kenta Cho, ABA Games, 2003) for the MiSTer, drawing with the Pinedra GPU through the ports'
# runtime. Builds in the pinedra-arm docker image (the build container), with the D compiler added to it, after the
# runtime has been put into the same WORKDIR:
#
#     ports/parsec47/build.sh WORKDIR
#
# The game is M-HT's version for D 2 and SDL2 (github.com/M-HT/parsec47) with parsec47-pinedra.patch: the changes
# README.md lists. libBulletML, which reads the bullet patterns, is not in it: its sources come from
# github.com/ledyba/noiz2sa, and bulletml_d.cpp has the C functions through which the game, in D, uses it. All of it
# is built with gdc 10, the D compiler of the image's Debian release.
#
# Out: WORKDIR/parsec47-mister/ with the program, run.sh, VERSION and the licences. The game's picture, music, sounds
# and bullet patterns come from the port's release: Pinedra Collection downloads them into the game's data folder
# (install.c's DEMOS).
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
checkout parsec47-src https://github.com/M-HT/parsec47.git 5ed5ed3be58f8f69e154d98e69938d56c6029f4f
checkout parsec47-bulletml https://github.com/ledyba/noiz2sa.git 15a739226b3a3bda2639d99ce61b5f69afd9f178
cp "$HERE/bulletml_d.cpp" "$W/parsec47-bulletml/"
git -C "$W/parsec47-src" apply --whitespace=nowarn "$HERE/parsec47-pinedra.patch"

rm -rf "$W/parsec47-obj" && mkdir "$W/parsec47-obj"
docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w /w/parsec47-src/sources pinedra-arm-d bash -euo pipefail -c '
ARCH="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard" O=/w/parsec47-obj
export FLAGS="-O2 -frelease -fdata-sections -ffunction-sections -fno-section-anchors $ARCH -Iimport -Isrc -fversion=BindSDL_Static -fversion=SDL_201 -fversion=SDL_Mixer_202"
find import src -name "*.d" ! -name dirent.d | xargs -P "$(nproc)" -I{} sh -c "arm-linux-gnueabihf-gdc-10 \$FLAGS -c -o $O/\$(echo {} | tr / _).o {}"
B=/w/parsec47-bulletml/src/bulletml
for f in /w/parsec47-bulletml/bulletml_d.cpp $B/bulletmlparser-tinyxml.cpp $B/bulletmlparser.cpp $B/bulletmltree.cpp $B/calc.cpp \
    $B/formula-variables.cpp $B/bulletmlrunner.cpp $B/bulletmlrunnerimpl.cpp $B/tinyxml/tinyxml.cpp $B/tinyxml/tinyxmlparser.cpp \
    $B/tinyxml/tinyxmlerror.cpp; do
    arm-linux-gnueabihf-g++ -O2 $ARCH -fsigned-char -w -std=gnu++98 -include cstring -include cstdlib -include cstdio \
        -I$B -c -o $O/xx_$(basename $f .cpp).o $f
done
arm-linux-gnueabihf-gdc-10 $ARCH -o $O/parsec47 $O/*.o -Wl,--gc-sections -static-libphobos -static-libgcc \
    -L/w/runtime/lib -Wl,-rpath-link,/w/runtime/lib -lGL -lSDL2_mixer -lSDL2 "$(arm-linux-gnueabihf-g++ -print-file-name=libstdc++.a)"
arm-linux-gnueabihf-strip $O/parsec47
'

O=$W/parsec47-mister
rm -rf "$O" && mkdir -p "$O"
cp "$W/parsec47-obj/parsec47" "$HERE/run.sh" "$HERE/VERSION" "$HERE/LICENSE-PARSEC47.txt" "$HERE/LICENSES-libraries.txt" "$O/"
chmod +x "$O/run.sh" "$O/parsec47"
echo "$O: $(du -sh "$O" | cut -f1)"

#!/bin/bash
# Build Z-LOCK after the Collection runtime.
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
checkout zlock-src https://github.com/M-HT/z-lock.git 2b0cac32ed5df982bc0ba9d92112bf79e6e7a179
checkout zlock-bulletml https://github.com/ledyba/noiz2sa.git 15a739226b3a3bda2639d99ce61b5f69afd9f178
cp "$HERE/bulletml_d.cpp" "$W/zlock-bulletml/"
git -C "$W/zlock-src" apply --whitespace=nowarn "$HERE/zlock-pinedra.patch"

rm -rf "$W/zlock-obj" && mkdir "$W/zlock-obj"
cp "$HERE/vorbis.c" "$W/zlock-obj/"
docker run --network none --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w /w/zlock-src/sources pinedra-arm-d bash -euo pipefail -c '
ARCH="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard" O=/w/zlock-obj
cp -r /usr/include/ogg /usr/include/vorbis "$O/"
arm-linux-gnueabihf-gcc $ARCH -O2 -I"$O" -I/w/runtime/sdl2/include/SDL2 -c "$O/vorbis.c" -o "$O/vorbis.o"
export FLAGS="-O2 -frelease -fdata-sections -ffunction-sections -fno-section-anchors $ARCH -Iimport -Iphobos -Isrc -fversion=FORCE_FULLSCREEN -fversion=BindSDL_Static -fversion=SDL_201 -fversion=SDL_Mixer_202"
find import phobos src -name "*.d" | xargs -P "$(nproc)" -I{} sh -c "arm-linux-gnueabihf-gdc-10 \$FLAGS -c -o $O/\$(echo {} | tr / _).o {}"
B=/w/zlock-bulletml/src/bulletml
for f in /w/zlock-bulletml/bulletml_d.cpp $B/bulletmlparser-tinyxml.cpp $B/bulletmlparser.cpp $B/bulletmltree.cpp $B/calc.cpp \
    $B/formula-variables.cpp $B/bulletmlrunner.cpp $B/bulletmlrunnerimpl.cpp $B/tinyxml/tinyxml.cpp $B/tinyxml/tinyxmlparser.cpp \
    $B/tinyxml/tinyxmlerror.cpp; do
    arm-linux-gnueabihf-g++ -O2 $ARCH -fsigned-char -w -std=gnu++98 -include cstring -include cstdlib -include cstdio \
        -I$B -c -o $O/xx_$(basename $f .cpp).o $f
done
arm-linux-gnueabihf-gdc-10 $ARCH -o $O/zlock $O/*.o -Wl,--wrap=Mix_LoadMUS,--gc-sections -static-libphobos -static-libgcc \
    -L/w/runtime/lib -Wl,-rpath-link,/w/runtime/lib -lGL -lSDL2_mixer -lSDL2 -l:libvorbisfile.so.3 "$(arm-linux-gnueabihf-g++ -print-file-name=libstdc++.a)"
arm-linux-gnueabihf-strip $O/zlock
'

O=$W/zlock-mister
rm -rf "$O" && mkdir -p "$O"
cp "$W/zlock-obj/zlock" "$HERE/run.sh" "$HERE/buttons.txt" "$HERE/VERSION" "$HERE/LICENSE-Z-LOCK.txt" "$HERE/LICENSES-libraries.txt" "$O/"
chmod +x "$O/run.sh" "$O/zlock"
echo "$O: $(du -sh "$O" | cut -f1)"

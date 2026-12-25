#!/bin/bash
# Build only the engine and cache generator. Get the game supplies the data on the device.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
W=$(cd "${1:?expected WORKDIR with runtime}" && pwd)
test -f "$W/runtime/lib/libSDL2-2.0.so.0" || { echo "Build the runtime first" >&2; exit 1; }
SRC=$(mktemp -d "$W/abuse-src.XXXXXXXX")
REV=fc0aa17d940afd6533ca67f74f8739a8865db902
TOML=be08ba2be2a964edcdb3d3e3ea8d100abc26f286
cd "$SRC"
git init -q
git remote add origin https://github.com/metinc/abuse.git
git fetch -q --depth=1 --filter=blob:none origin "$REV"
git checkout -q "$REV" -- src AUTHORS COPYING COPYING.GPL COPYING.WTFPL COPYING.toml11
for patch in "$HERE"/*.patch; do
    git apply "$patch"
done
curl -fsSL --retry 3 "https://raw.githubusercontent.com/ToruNiina/toml11/$TOML/single_include/toml.hpp" -o port/toml.hpp
echo '71a65e312d8375f4fdbca3b921c6e3d9255058ea964071dd36f674183047d260  port/toml.hpp' | sha256sum -c -
cp "$HERE"/{build-engine.py,music-cache.cpp,mix.h} .
docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w "/w/$(basename "$SRC")" pinedra-arm bash -ec '
    python3 build-engine.py /w/runtime package
    L=/usr/lib/arm-linux-gnueabihf
    arm-linux-gnueabihf-g++ -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -std=c++17 -Wall -Wextra \
        -static-libstdc++ -static-libgcc -o package/abuse-cache music-cache.cpp \
        "$L/libvorbisenc.a" "$L/libvorbis.a" "$L/libogg.a" -ldl -lm
    arm-linux-gnueabihf-strip package/abuse-cache
    cp /usr/share/doc/libvorbis-dev/copyright package/LICENSE-libvorbis.txt
    cp /usr/share/doc/libogg-dev/copyright package/LICENSE-libogg.txt
'
# The ES2 executable has a different renderer. Keep its patches out of abuse-full.
# Build against the same pinned GLES library that Collection installs, in a
# private work directory so a concurrent es2core build is left alone.
"$HERE/../es2core/build.sh" "$SRC"
mkdir es2
cp -R src port build-engine.py es2/
git apply --directory=es2 "$HERE"/es2/*.patch
docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w "/w/$(basename "$SRC")/es2" pinedra-arm \
    python3 build-engine.py /w/runtime ../package ../es2core-mister/lib
cp "$HERE"/{run.sh,abuse-es2.sh,VERSION,settings.default.toml,effects.default.txt} package/
cp COPYING package/LICENSE-Abuse.txt
cp COPYING.GPL package/LICENSE-Abuse-GPL.txt
cp COPYING.WTFPL package/LICENSE-Abuse-WTFPL.txt
cp COPYING.toml11 package/LICENSE-toml11.txt
cp AUTHORS package/AUTHORS-Abuse.txt
chmod +x package/run.sh package/abuse-es2.sh
mkdir -p "$W/abuse-mister"
cp -a package/. "$W/abuse-mister/"

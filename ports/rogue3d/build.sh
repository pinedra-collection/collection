#!/bin/bash
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
W=$(cd "$1" && pwd)
PIN=9ccb66c6fd02b7fc3206066d768c87c89298b6e4
test -f "$W/runtime/lib/libGL.so.1" || { echo "Run the top-level build.sh WORKDIR rogue3d first"; exit 1; }

src=${SCOUNDREL_DIR:-$W/scoundrel}
[ -d "$src" ] || gh repo clone joankaradimov/scoundrel "$src" -- --no-checkout
D=$(mktemp -d "$W/rogue3d-build.XXXXXX")
trap 'rm -rf "$D"' EXIT
git -C "$src" archive "$PIN" include src | tar xf - -C "$D"
(cd "$D" && GIT_CEILING_DIRECTORIES="$W" git apply --no-index --unidiff-zero "$HERE/arm.patch")
cp -R "$HERE/pinedra" "$D/"
docker run --rm --network none -u "$(id -u):$(id -g)" -e JOBS="${JOBS:-4}" \
    -v "$D:/s" -v "$W/runtime:/rt:ro" -w /s pinedra-arm bash -ec '
        g++ -std=gnu++2a -ffunction-sections -fdata-sections -I/rt/include -I/rt/sdl2/include/SDL2 -Wl,--gc-sections \
            pinedra/tests/pinedra_controls.cpp pinedra/options.cpp -o /tmp/pinedra_controls
        (cd /tmp && ./pinedra_controls)
        make -j"$JOBS" -f pinedra/Makefile
        arm-linux-gnueabihf-strip -o rogue3d build/rs3d
        arm-linux-gnueabihf-readelf -d rogue3d | grep NEEDED
    '

O="$W/rogue3d-mister"
mkdir -p "$O"
install -m 755 "$D/rogue3d" "$HERE/run.sh" "$O/"
install -m 644 "$HERE"/{VERSION,README.md,buttons.txt} "$HERE"/pinedra/LICENSE_* "$O/"

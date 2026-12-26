#!/bin/bash
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
W=$(cd "$1" && pwd)
PIN=0b0dfa3669037df38005cf9f070e62be37348c13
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
        make -j"$JOBS" -f pinedra/Makefile
        arm-linux-gnueabihf-strip -o rogue3d build/rs3d
        arm-linux-gnueabihf-readelf -d rogue3d | grep NEEDED
    '

# Only the launcher goes into Collection artifacts pending engine redistribution review.
O="$W/rogue3d-mister"
mkdir -p "$O" "$W/rogue3d-local"
test ! -e "$O/rogue3d" || { echo "Use a clean work directory without a previous engine" >&2; exit 1; }
install -m 755 "$HERE/run.sh" "$O/"
install -m 644 "$HERE"/{VERSION,README.md,buttons.txt} "$HERE"/pinedra/LICENSE_* "$O/"
install -m 755 "$D/rogue3d" "$W/rogue3d-local/"
echo "For local testing copy $W/rogue3d-local/rogue3d beside run.sh on the card."

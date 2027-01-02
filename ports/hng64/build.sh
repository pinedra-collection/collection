#!/bin/bash
# build.sh - The program of the games of SNK's Hyper Neo Geo 64, which those games share (ports/launcher/shared.txt):
# compiled from its own repository at the commit below, in the pinedra-arm image.
#
#     ports/hng64/build.sh WORKDIR
#
# Out: WORKDIR/hng64-mister/ with hng64 (the program, for all of the games), start.sh, prepare.sh, roms.py, VERSION and
# the licences, for /media/fat/pinedra/hng64/ on the MiSTer. No game data goes in.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
REPO=https://github.com/ppriest/hng64-pinedra.git
COMMIT=c9c3a83ee604fb4f1f6c3cb9cb15485a1d08e66b
S=$W/hng64-src
[ -d "$S/.git" ] || git clone -q "$REPO" "$S"
git -C "$S" cat-file -e "$COMMIT^{commit}" 2> /dev/null || git -C "$S" fetch -q origin
git -C "$S" checkout -q -f "$COMMIT"
docker run --rm --network none -u "$(id -u):$(id -g)" -v "$S:/w" -w /w pinedra-arm bash -e -c '
sh bench/build_run.sh hng64
arm-linux-gnueabihf-strip build/arm/hng64
'
O=$W/hng64-mister
rm -rf "$O"
mkdir -p "$O"
install -m 755 "$S/build/arm/hng64" "$HERE/start.sh" "$HERE/prepare.sh" "$O/"
cp "$HERE/roms.py" "$HERE/VERSION" "$O/"
cp "$S/COPYING" "$S/NOTICE.md" "$S/src/port/LICENSE-DejaVu.txt" "$O/"
ls -l "$O"

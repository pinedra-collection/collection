#!/bin/bash
# build.sh WORKDIR - Samurai Shodown 64 - Warriors Rage: its scripts into WORKDIR/sams64-2-mister/. The program and the core are in folders
# that the Hyper Neo Geo 64 games share, ports/hng64 and ports/hng64core, each with its own build.sh.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O=$W/sams64-2-mister
rm -rf "$O"
mkdir -p "$O"
install -m 755 "$HERE/run.sh" "$HERE/prepare.sh" "$O/"
cp "$HERE/buttons.txt" "$HERE/osd.txt" "$HERE/VERSION" "$O/"
ls -l "$O"

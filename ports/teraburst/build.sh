#!/bin/bash
# build.sh WORKDIR - Teraburst: its scripts into WORKDIR/teraburst-mister/. The program and the core are in folders that the Hornet
# games share, ports/hornet and ports/hornetcore, each with its own build.sh.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O=$W/teraburst-mister
rm -rf "$O"
mkdir -p "$O"
install -m 755 "$HERE/run.sh" "$HERE/prepare.sh" "$O/"
cp "$HERE/buttons.txt" "$HERE/osd.txt" "$HERE/osd_fixed.txt" "$HERE/VERSION" "$O/"
ls -l "$O"

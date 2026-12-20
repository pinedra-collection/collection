#!/bin/bash
# Crazy Taxi's install rules, on made-up files: one entry for the arcade game and the Dreamcast game. The arcade
# game's two zip files are taken only together, into arcade/ as they are; a Dreamcast disc image's folder (a .gdi
# with its tracks) or a sheet with its tracks goes into dc/disc; either version is enough.
set -eu
cd "$(dirname "$0")/.."
T=$(mktemp -d "${TMPDIR:-/tmp}/ctinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" crazytaxi crazytaxi "$T/tools" "$@" > "$T/plan"; }
# the ROM set without the BIOS set: nothing to take
touch "$T/install/crzytaxi.zip"
plan
grep -q "plan: 0 files" "$T/plan"
touch "$T/install/naomi.zip"
plan install
grep -q "plan: 2 files" "$T/plan"
test -f "$T/crazytaxi/arcade/crzytaxi.zip"
test -f "$T/crazytaxi/arcade/naomi.zip"
# the Dreamcast disc beside it, later: a folder with the image
D="$T/install/Crazy Taxi (Europe) (En,Ja)"
mkdir -p "$D"
touch "$D/Crazy Taxi (Europe) (En,Ja).gdi" "$D/track01.bin" "$D/track02.raw" "$D/track03.bin"
plan install
grep -q "plan: 4 files" "$T/plan"
test -f "$T/crazytaxi/dc/disc/Crazy Taxi (Europe) (En,Ja).gdi"
test -f "$T/crazytaxi/dc/disc/track03.bin"
test -f "$T/crazytaxi/arcade/crzytaxi.zip"
# a sheet with its tracks at the install folder's top, as the dumps name them
C="Crazy Taxi (Europe) (En,Ja)"
rm -rf "$T/crazytaxi/dc"
touch "$T/install/$C.cue" "$T/install/$C (Track 1).bin" "$T/install/$C (Track 3).bin"
plan install
test -f "$T/crazytaxi/dc/disc/$C.cue"
test -f "$T/crazytaxi/dc/disc/$C (Track 3).bin"

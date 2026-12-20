#!/bin/bash
# Crazy Taxi's two install rules, on made-up files: the arcade game takes its two zip files, both needed, as they
# are; the Dreamcast game takes a disc image's folder (a .gdi with its tracks) into disc/.
set -eu
cd "$(dirname "$0")/.."
T=$(mktemp -d "${TMPDIR:-/tmp}/ctinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" "$1" "$1" "$T/tools" "${@:2}" > "$T/plan"; }
touch "$T/install/crzytaxi.zip"
plan crazytaxi
grep -q "complete 0, missing 'naomi.zip'" "$T/plan"
touch "$T/install/naomi.zip"
plan crazytaxi install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/crazytaxi/crzytaxi.zip"
test -f "$T/crazytaxi/naomi.zip"
D="$T/install/Crazy Taxi (Europe) (En,Ja)"
mkdir -p "$D"
touch "$D/Crazy Taxi (Europe) (En,Ja).gdi" "$D/track01.bin" "$D/track02.raw" "$D/track03.bin"
plan crazytaxi-dc install
grep -q "plan: 4 files" "$T/plan"
test -f "$T/crazytaxi-dc/disc/Crazy Taxi (Europe) (En,Ja).gdi"
test -f "$T/crazytaxi-dc/disc/track03.bin"
# a sheet with its tracks at the install folder's top, as the dumps name them
C="Crazy Taxi (Europe) (En,Ja)"
rm -rf "$T/crazytaxi-dc"
touch "$T/install/$C.cue" "$T/install/$C (Track 1).bin" "$T/install/$C (Track 3).bin"
plan crazytaxi-dc install
test -f "$T/crazytaxi-dc/disc/$C.cue"
test -f "$T/crazytaxi-dc/disc/$C (Track 3).bin"

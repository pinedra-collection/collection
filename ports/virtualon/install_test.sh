#!/bin/bash
# Virtual-On's install rules, on made-up files: one entry for the arcade game and the Dreamcast game. The arcade game's two zip
# files are taken only together, into arcade/ as they are; the US Dreamcast disc's .gdi, known by the header its data track starts
# with (the product number and version), goes into dc/disc with the tracks it names; another region's disc stays where it is, with
# its tracks. Either version is enough.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/voinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" virtualon virtualon "$T/tools" "$@" > "$T/plan"; }
# a track whose first sector (raw, 2352 bytes: the data 16 bytes in) holds a disc header: PRODUCT, VERSION
track() {
    python3 -c '
import sys
h = b"SEGA SEGAKATANA SEGA ENTERPRISES".ljust(0x40) + sys.argv[2].encode().ljust(10) + sys.argv[3].encode()
open(sys.argv[1], "wb").write(bytes(16) + h.ljust(2048) + bytes(288))' "$1" "$2" "$3"
}
sheet() { printf '3\r\n1 0 4 2352 track01.bin 0\r\n2 450 0 2352 track02.raw 0\r\n3 45000 4 2352 track03.bin 0\r\n' > "$1"; }
# the ROM set without the BIOS set: nothing to take; then both
touch "$T/install/vonot.zip"
plan
grep -q "plan: 0 files" "$T/plan"
touch "$T/install/naomi.zip"
plan install
grep -q "plan: 2 files" "$T/plan"
test -f "$T/virtualon/arcade/vonot.zip" && test -f "$T/virtualon/arcade/naomi.zip"
test -f "$T/install/naomi.zip"                 # (copied: other games take it too)
# the US disc beside it, later, in a folder of any name
mkdir -p "$T/install/my disc"
sheet "$T/install/my disc/disc.gdi"
touch "$T/install/my disc/track01.bin" "$T/install/my disc/track02.raw"
track "$T/install/my disc/track03.bin" T13004N V1.000
plan install
grep -q "plan: 4 files" "$T/plan"
test -f "$T/virtualon/dc/disc/disc.gdi" && test -f "$T/virtualon/dc/disc/track01.bin" &&
    test -f "$T/virtualon/dc/disc/track02.raw" && test -f "$T/virtualon/dc/disc/track03.bin"
test -f "$T/virtualon/arcade/vonot.zip"
# another disc, and the same at another version: they stay, with their tracks
rm -rf "$T/virtualon" "$T/install"
mkdir -p "$T/install/other" "$T/install/later"
sheet "$T/install/other/disc.gdi"
touch "$T/install/other/track01.bin" "$T/install/other/track02.raw"
track "$T/install/other/track03.bin" MK-51000 V1.005
sheet "$T/install/later/disc.gdi"
touch "$T/install/later/track01.bin" "$T/install/later/track02.raw"
track "$T/install/later/track03.bin" T13004N V1.001
plan install
grep -q "plan: 0 files" "$T/plan"
test -f "$T/install/other/disc.gdi" && test -f "$T/install/other/track03.bin" && test ! -e "$T/virtualon/dc/disc/disc.gdi"
# the US disc's sheet put straight into the install folder, its tracks beside it
rm -rf "$T/install"
mkdir -p "$T/install"
sheet "$T/install/Virtual On.gdi"
touch "$T/install/track01.bin" "$T/install/track02.raw"
track "$T/install/track03.bin" T13004N V1.000
plan install
grep -q "plan: 4 files" "$T/plan"
test -f "$T/virtualon/dc/disc/Virtual On.gdi" && test -f "$T/virtualon/dc/disc/track03.bin"
echo "virtualon: install rules ok"

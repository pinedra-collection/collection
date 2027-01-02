#!/bin/bash
# Daytona USA's install rules, on made-up files: one entry for the arcade game and the Dreamcast game. The arcade game's zip goes
# into arcade/ as it is; the US disc's .gdi, known by the header its data track starts with (the product number and version), goes
# into dc/disc with the tracks it names; another region's disc stays where it is, with its tracks. Either version is enough.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/dayinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" daytonausa daytonausa "$T/tools" "$@" > "$T/plan"; }
# a track whose first sector (raw, 2352 bytes: the data 16 bytes in) holds a disc header: PRODUCT, VERSION
track() {
    python3 -c '
import sys
h = b"SEGA SEGAKATANA SEGA ENTERPRISES".ljust(0x40) + sys.argv[2].encode().ljust(10) + sys.argv[3].encode()
open(sys.argv[1], "wb").write(bytes(16) + h.ljust(2048) + bytes(288))' "$1" "$2" "$3"
}
sheet() { printf '3\r\n1 0 4 2352 track01.bin 0\r\n2 450 0 2352 track02.raw 0\r\n3 45000 4 2352 track03.bin 0\r\n' > "$1"; }
# the arcade game's ROM set alone
touch "$T/install/daytona.zip"
plan install
grep -q "plan: 1 files" "$T/plan"
test -f "$T/daytonausa/arcade/daytona.zip"
# the US disc beside it, later, in a folder of any name
mkdir -p "$T/install/my disc"
sheet "$T/install/my disc/disc.gdi"
touch "$T/install/my disc/track01.bin" "$T/install/my disc/track02.raw"
track "$T/install/my disc/track03.bin" MK-51037 V1.004
plan install
grep -q "plan: 4 files" "$T/plan"
test -f "$T/daytonausa/dc/disc/disc.gdi" && test -f "$T/daytonausa/dc/disc/track01.bin" &&
    test -f "$T/daytonausa/dc/disc/track02.raw" && test -f "$T/daytonausa/dc/disc/track03.bin"
# another disc, and the same at another version: they stay, with their tracks
rm -rf "$T/daytonausa" "$T/install"
mkdir -p "$T/install/other" "$T/install/later"
sheet "$T/install/other/disc.gdi"
touch "$T/install/other/track01.bin" "$T/install/other/track02.raw"
track "$T/install/other/track03.bin" MK-51000 V1.005
sheet "$T/install/later/disc.gdi"
touch "$T/install/later/track01.bin" "$T/install/later/track02.raw"
track "$T/install/later/track03.bin" MK-51037 V1.005
plan install
grep -q "plan: 0 files" "$T/plan"
test -f "$T/install/other/disc.gdi" && test -f "$T/install/other/track03.bin" && test ! -e "$T/daytonausa/dc/disc/disc.gdi"
echo "daytonausa: install rules ok"

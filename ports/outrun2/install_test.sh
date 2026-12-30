#!/bin/bash
# OutRun 2's install rules, on made-up files: the disc that ArkRetro's converter wrote, known by the title in its header, and the
# PS2 disc's image, known by its volume's name.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/orinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
fail() { echo "outrun2_install: FAILED: $*: $(head -n 1 "$T/plan")"; exit 1; }
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" outrun2 outrun2 "$T/tools" "$@" > "$T/plan"; }
again() { rm -rf "$T/install"/* "$T/outrun2"; }
disc() {                                # disc FOLDER TITLE [PRODUCT]
    mkdir -p "$T/install/$1"
    printf '3\r\n1 0 4 2048 track01.iso 0\r\n2 600 0 2352 track02.raw 0\r\n3 45000 4 2048 track03.iso 0\r\n' > "$T/install/$1/disc.gdi"
    touch "$T/install/$1/track01.iso" "$T/install/$1/track02.raw"
    printf '%-64s%-64s%-128s' "SEGA SEGAKATANA" "$(printf %-10s "${3:-ORC2CDC}")V1.000" "$2" > "$T/install/$1/track03.iso"
}
image() {                               # image FILE VOLUME PROGRAM
    { head -c 32768 /dev/zero; printf '\1CD001\1\0%-32s%-32s' PLAYSTATION "$2"; head -c 86 /dev/zero; printf '\21\0\0\0'
      head -c 1886 /dev/zero; printf '%-2048s' "$3;1"; } > "$T/install/$1"
}
# the converter's other game has the same product number: it stays
disc OutRun_RetroCars "OUTRUN RETROCARS REV 2.15.43"
plan
grep -q "^plan: 0 files, .*complete 0" "$T/plan" || fail "another game's disc"
# the disc, whatever its folder is called, or with none; the converter's work folder stays
for name in OutRun2006_DC "New folder" .; do
    again
    disc "$name" "OUTRUN DC REV 3.9.21"
    mkdir -p "$T/install/$name/trabajo"
    touch "$T/install/$name/trabajo/CAR.PAK"
    plan install
    grep -q "^plan: 4 files, .*complete 1" "$T/plan" || fail "the disc in $name"
    for f in disc.gdi track01.iso track02.raw track03.iso; do [ -f "$T/outrun2/disc/$f" ] || fail "$name: no $f"; done
done
# since 3.9.30 each of the converter's games has a product number of its own
again
disc RetroCars "OUTRUN DC RETROCARS" ORC2CDC-R
plan
grep -q "^plan: 0 files, .*complete 0" "$T/plan" || fail "the other game's new disc"
again
disc Prueba "OUTRUN DC PRUEBA"
plan install
grep -q "^plan: 4 files, .*complete 1" "$T/plan" || fail "the disc of 3.9.29"
again
disc Clasica "OUTRUN DC CLASICA" ORC2CDC-C
plan install
grep -q "^plan: 4 files, .*complete 1" "$T/plan" || fail "the disc since 3.9.30"
# two other discs whose files have the same names stay; the sheet may have another name
for first in "OUTRUN RETROCARS REV 2.15.43" "OUTRUN DC REV 3.9.25"; do
    again
    disc A "$first"
    disc M "ANOTHER GAME"
    [ "$first" = "OUTRUN DC REV 3.9.25" ] && { mine=A; disc Z "OUTRUN RETROCARS REV 2.15.43"; } || { mine=Z; disc Z "OUTRUN DC REV 3.9.25"; }
    mv "$T/install/$mine/disc.gdi" "$T/install/$mine/OutRun 2.gdi"
    plan install
    grep -q "^plan: 4 files, .*complete 1" "$T/plan" && [ -f "$T/outrun2/disc/OutRun 2.gdi" ] || fail "the disc among others"
    [ "$(find "$T/install" -name disc.gdi | wc -l)" = 2 ] || fail "another game's disc left the install folder"
done
# the PS2 disc's image beside it, under any name; another PS2 disc stays, and so do the game's American disc and a file named
# like the game that is not
again
disc OutRun2006_DC "OUTRUN DC REV 3.9.25"
image mine.iso OUTRUNC2C SLES_539.98
image other.iso OTHERGAME SLES_539.98
image american.iso OUTRUNC2C SLUS_213.18
touch "$T/install/OutRun 2006.iso"
plan install
grep -q "^plan: 5 files, .*complete 1" "$T/plan" || fail "the PS2 disc's image"
[ -f "$T/outrun2/ps2/mine.iso" ] || fail "no ps2/mine.iso"
[ -f "$T/install/other.iso" ] && [ -f "$T/install/american.iso" ] && [ -f "$T/install/OutRun 2006.iso" ] || fail "another image left the install folder"
# the PS2 disc's image alone is not enough
again
image mine.iso OUTRUNC2C SLES_539.98
plan
grep -q "complete 0, missing '\*.gdi'" "$T/plan" || fail "the PS2 disc alone"
echo "outrun2_install: OK"

#!/bin/bash
# blood/dataz_test.sh - the host check of the CD's way: dataz.py (the files out of an InstallShield 3 archive) and
# prepare.sh (Blood's files out of the CD's DATA.Z after the install), on archives made here of made-up files
# (dataz_make.py: no game data). The same files stored and packed give the same bytes; prepare.sh says how many
# lines come and prints that many, puts the game's files into the data folder and the add-on's into cryptic/, and
# does nothing the second time; an archive with another version's BLOOD.RFF, one that is cut off and a file that
# is no archive are told in the last line with status 1. Status 0 when all is as meant.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
T=$(mktemp -d "${TMPDIR:-/tmp}/dataz.XXXXXX")
trap 'rm -rf "$T"' EXIT
export PYTHONDONTWRITEBYTECODE=1
fail() { echo "blood_dataz: FAILED: $*"; exit 1; }
make() { python3 "$HERE/dataz_make.py" "$@"; }
dataz() { python3 "$HERE/dataz.py" "$@"; }

# 1 stored and packed: the same bytes, the sizes of the listing, names in capitals, folders left out
make "$T/stored.z" 'readme.txt=407' 'Images\icon.png=11864' 'Text\licence.txt=70000'
make "$T/packed.z" 'readme.txt=407:packed' 'Images\icon.png=11864:packed' 'Text\licence.txt=70000:packed'
[ "$(dataz list "$T/packed.z" | tr '\n' ' ')" = '407 readme.txt 11864 Images\icon.png 70000 Text\licence.txt ' ] ||
    fail "the listing: $(dataz list "$T/packed.z" | tr '\n' ' ')"
dataz extract "$T/stored.z" "$T/stored" > /dev/null || fail "the stored archive"
dataz extract "$T/packed.z" "$T/packed" > "$T/packed.out" || fail "the packed archive: $(tail -n 1 "$T/packed.out")"
[ "$(ls "$T/packed" | tr '\n' ' ')" = "ICON.PNG LICENCE.TXT README.TXT " ] || fail "the names: $(ls "$T/packed" | tr '\n' ' ')"
for f in ICON.PNG LICENCE.TXT README.TXT; do cmp -s "$T/stored/$f" "$T/packed/$f" || fail "$f differs, stored and packed"; done
[ "$(stat -c %s "$T/packed/LICENCE.TXT")" = 70000 ] || fail "a size"
[ "$(head -c 22 "$T/packed/LICENCE.TXT")" = 'Text\licence.txtText\l' ] || fail "the bytes: $(head -c 22 "$T/packed/LICENCE.TXT")"
[ "$(dataz lines "$T/packed.z")" = "$(wc -l < "$T/packed.out")" ] || fail "the lines told and printed"
# patterns: a name in any case, with * ? [..]
[ "$(dataz list "$T/packed.z" 'README.*' 'ICON.P[MN]G' | wc -l)" = 2 ] || fail "the patterns"

# 2 prepare.sh: a package folder with the scripts, its data folder with the CD's archive
cd_archive() {     # FILE [BLOOD.RFF's size]
    make "$1" "BLOOD.RFF=${2:-9570681}" SOUNDS.RFF=28552775 GUI.RFF=7351:packed SURFACE.DAT=4096 BLOOD.INI=13092:packed \
        TILES000.ART=1000 TILES009.ART=1000:packed TILES017.ART=1000 TILES020.ART=1000 BLOOD.EXE=5000:packed \
        'CRYPTIC\CRYPTIC.INI=4035:packed' 'CRYPTIC\CP01.MAP=2000' 'CRYPTIC\CPART07.AR_=3000' 'CRYPTIC\CPART15.AR_=3000'
}
pkg() { mkdir -p "$T/$1/data"; cp "$HERE/prepare.sh" "$HERE/dataz.py" "$T/$1/"; }
pkg cd; cd_archive "$T/cd/data/DATA.Z"
sh "$T/cd/prepare.sh" > "$T/cd.out" || fail "prepare.sh: $(tail -n 1 "$T/cd.out")"
n=$(sed -n 's/^expect //p' "$T/cd.out")
[ "$n" -gt 0 ] && [ "$(( $(wc -l < "$T/cd.out") - 1 ))" = "$n" ] || fail "prepare.sh: expect $n, $(( $(wc -l < "$T/cd.out") - 1 )) lines"
for f in BLOOD.RFF SOUNDS.RFF GUI.RFF SURFACE.DAT BLOOD.INI TILES000.ART TILES009.ART TILES017.ART; do
    [ -f "$T/cd/data/$f" ] || fail "prepare.sh: no $f"
done
[ "$(stat -c %s "$T/cd/data/BLOOD.RFF")" = 9570681 ] && [ "$(stat -c %s "$T/cd/data/SOUNDS.RFF")" = 28552775 ] || fail "prepare.sh: a size"
[ "$(head -c 18 "$T/cd/data/BLOOD.INI")" = BLOOD.INIBLOOD.INI ] || fail "prepare.sh: BLOOD.INI's bytes"
[ ! -e "$T/cd/data/BLOOD.EXE" ] && [ ! -e "$T/cd/data/TILES020.ART" ] || fail "prepare.sh: a file that is not the game's data"
[ "$(ls "$T/cd/data/cryptic" | tr '\n' ' ')" = "CP01.MAP CPART07.AR_ CPART15.AR_ CRYPTIC.INI " ] || fail "prepare.sh: cryptic/: $(ls "$T/cd/data/cryptic" | tr '\n' ' ')"
[ -f "$T/cd/data/DATA.Z" ] || fail "prepare.sh: the archive is gone"
[ -z "$(find "$T/cd/data" -name '*.part')" ] || fail "prepare.sh: an unfinished file was left"
# the second time, and a folder with the files and no archive: nothing to make
[ "$(sh "$T/cd/prepare.sh")" = "expect 0" ] || fail "prepare.sh: the second time"
pkg loose; truncate -s 9570681 "$T/loose/data/BLOOD.RFF"
[ "$(sh "$T/loose/prepare.sh")" = "expect 0" ] || fail "prepare.sh: a folder without the archive"

# 3 another version's BLOOD.RFF in the archive: told, and not left behind
pkg older; cd_archive "$T/older/data/DATA.Z" 9000000
if sh "$T/older/prepare.sh" > "$T/older.out"; then fail "another version: status 0"; fi
case "$(tail -n 1 "$T/older.out")" in *"version 1.21"*) ;; *) fail "another version: $(tail -n 1 "$T/older.out")";; esac
[ ! -e "$T/older/data/BLOOD.RFF" ] || fail "another version: its BLOOD.RFF was left"

# 4 an archive that is cut off (its table is at its end), one whose packed file is damaged, a file that is none
pkg cut; head -c 3000000 "$T/cd/data/DATA.Z" > "$T/cut/data/DATA.Z"
if sh "$T/cut/prepare.sh" > "$T/cut.out"; then fail "cut off: status 0"; fi
case "$(tail -n 1 "$T/cut.out")" in "DATA.Z is cut off"*) ;; *) fail "cut off: $(tail -n 1 "$T/cut.out")";; esac
make "$T/bad.z" 'A.TXT=5000:packed'
printf '\377\377\377\377\377\377\377\377' | dd of="$T/bad.z" bs=1 seek=2000 conv=notrunc 2> /dev/null
if dataz extract "$T/bad.z" "$T/bad" > "$T/bad.out"; then fail "damaged: status 0"; fi
case "$(tail -n 1 "$T/bad.out")" in "A.TXT in bad.z "*) ;; *) fail "damaged: $(tail -n 1 "$T/bad.out")";; esac
[ ! -e "$T/bad/A.TXT" ] || fail "damaged: the file was written"
pkg none; echo "no archive" > "$T/none/data/DATA.Z"
if sh "$T/none/prepare.sh" > "$T/none.out"; then fail "no archive: status 0"; fi
[ "$(tail -n 1 "$T/none.out")" = "DATA.Z is not an InstallShield 3 archive" ] || fail "no archive: $(tail -n 1 "$T/none.out")"
echo "blood_dataz: ok"

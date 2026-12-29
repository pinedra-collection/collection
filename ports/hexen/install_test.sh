#!/bin/bash
# hexen/install_test.sh - the host check of Hexen's, Deathkings' and Heretic's install rules (install.c):
# the plans Config makes for GOG's setup file of Heretic + Hexen (its real listing,
# tests/hh-gog-setup.list, printed by a stand-in for innoextract), for the installed package's
# folder whole, for a DOS game's data file alone, for the 2025 edition's files alone (not taken: the
# package holds two files of each name, told apart by their sizes, and the DOS game's is the one
# the engine plays), and into a game directory that has the file already. The stand-in files have
# the listing's sizes (sparse). Status 0 when every plan is as meant.
cd "$(dirname "$0")/../config" || exit 1
T=$(mktemp -d "${TMPDIR:-/tmp}/hhinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread || { echo "hh_install: insttest does not build"; exit 1; }
mkdir "$T/tools"
printf '#!/bin/sh\ncase " $* " in *" -l "*) cat "%s";; *) exit 1;; esac\n' "$PWD/tests/hh-gog-setup.list" > "$T/tools/innoextract"
chmod +x "$T/tools/innoextract"
SETUP="setup_heretic_plus_hexen_4790-v2_(64bit)_(86300).exe"
bad=0
# the files of GOG's installation, as the listing names them (without the films, the music and the
# installer's own: large and not taken)
gog_tree() { while read -r size path; do case "$path" in movies/* | tmp/* | __redist/* | *_mus_*) continue;; esac
        mkdir -p "$1/$(dirname "$path")"; truncate -s "$size" "$1/$path"; done < tests/hh-gog-setup.list; }
plan() { "$T/insttest" "$T/$1" "$2" hexen "$T/tools" > "$T/$1.$2.out" 2>&1; }
# check NAME GAME FILES COMPLETE MISSING [the one file's source's end] [its destination]
check() {
    local o="$T/$1.$2.out" head line
    head=$(head -1 "$o")
    case "$head" in "plan: $3 files, "*"complete $4, missing '$5',"*) ;; *) echo "FAILED: $1 ($2): $head"; bad=1; return;; esac
    if [ -n "${6:-}" ]; then
        line=$(grep -e " -> " "$o")
        case "$line" in *"$6 -> $7") ;; *) echo "FAILED: $1 ($2): $line, not $6 -> $7"; bad=1; return;; esac
    fi
    echo "$1 ($2): $3 files, complete $4${5:+, missing $5}${6:+: $6 -> $7}"
}
three() {   # NAME: all three games' one file each, the DOS game's
    plan $1 hexen; check $1 hexen 1 1 "" "base/hexen/HEXEN.WAD" /hexen/hexen.wad
    plan $1 deathkings; check $1 deathkings 1 1 "" "base/hexendk/HEXDD.WAD" /hexen/deathkings/hexdd.wad
    plan $1 heretic; check $1 heretic 1 1 "" "base/heretic/HERETIC.WAD" /hexen/heretic/heretic.wad
}

# 1 GOG's setup file as it is
mkdir -p "$T/setup/install" "$T/setup/hexen"; echo x > "$T/setup/install/$SETUP"
three setup
# 2 the installed package's folder, whole: the edition's hexen.wad at its top, the DOS game's below
mkdir -p "$T/folder/install" "$T/folder/hexen"; gog_tree "$T/folder/install/Heretic + Hexen"
[ -f "$T/folder/install/Heretic + Hexen/hexen.wad" ] && [ -f "$T/folder/install/Heretic + Hexen/dos/base/hexen/HEXEN.WAD" ] \
    || { echo "FAILED: the stand-in folder lacks one of the two hexen.wad"; bad=1; }
three folder
# 3 the DOS games' data files alone, loose in the install folder, in capitals and in lower case
mkdir -p "$T/alone/install" "$T/alone/hexen"
truncate -s 20083672 "$T/alone/install/HEXEN.WAD"; truncate -s 14189976 "$T/alone/install/heretic.wad"
plan alone hexen; check alone hexen 1 1 "" "install/HEXEN.WAD" /hexen/hexen.wad
plan alone heretic; check alone heretic 1 1 "" "install/heretic.wad" /hexen/heretic/heretic.wad
plan alone deathkings; check alone deathkings 0 0 "hexdd.wad"
# 4 the 2025 edition's files alone, with the listing's sizes, and beside a DOS game's programs: none is taken
mkdir -p "$T/edition/install/HH" "$T/edition/hexen"
truncate -s 26897845 "$T/edition/install/HH/hexen.wad"; truncate -s 4639098 "$T/edition/install/HH/hexdd.wad"
truncate -s 25899833 "$T/edition/install/HH/heretic.wad"
for f in heretic_gog.exe ipxsetup.exe hexendk.exe hexen.exe; do echo x > "$T/edition/install/HH/$f"; done
plan edition hexen; check edition hexen 0 0 "hexen.wad"
plan edition deathkings; check edition deathkings 0 0 "hexdd.wad"
plan edition heretic; check edition heretic 0 0 "heretic.wad"
# 5 a game directory that has the files: nothing to do
mkdir -p "$T/there/install" "$T/there/hexen/deathkings" "$T/there/hexen/heretic"; echo x > "$T/there/install/$SETUP"
echo x > "$T/there/hexen/hexen.wad"; echo x > "$T/there/hexen/deathkings/hexdd.wad"; echo x > "$T/there/hexen/heretic/heretic.wad"
for g in hexen deathkings heretic; do plan there $g; check there $g 0 1 ""; done
# the page's words
grep -q "on GOG and Steam (Heretic + Hexen)" "$T/setup.hexen.out" && grep -q "$SETUP" "$T/setup.hexen.out" \
    || { echo "FAILED: the ways' words"; bad=1; }
sed -n '/^Hexen is on/,$p' "$T/setup.hexen.out" | sed 's/^/  /'
sed -n '/^Heretic: Shadow/,$p' "$T/setup.heretic.out" | sed 's/^/  /'
[ $bad = 0 ] && echo "hh_install: ok" || echo "hh_install: FAILED"
exit $bad

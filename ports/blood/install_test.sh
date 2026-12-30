#!/bin/bash
# blood/install_test.sh - the host check of Blood's and Cryptic Passage's install rules (install.c), on made-up
# files with the real ones' names and sizes (sparse, no game data): the folder of One Unit Whole Blood gives both
# games, each file under its name in capitals, the add-on's in cryptic/; another version's BLOOD.RFF (another size)
# stays in the install folder with everything beside it; art files of the same names in another game's folder are
# not taken; a folder without the add-on gives Blood alone. Status 0 when every plan is as meant.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/bloodinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
fail() { echo "blood_install: FAILED: $*"; exit 1; }
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir "$T/tools"
plan() { "$T/insttest" "$T/$1" "$2" blood "$T/tools" ${3:-} > "$T/$1.$2.out" 2>&1 || true; }
head1() { head -n 1 "$T/$1.$2.out"; }
# the game's folder as it is installed on a PC, in small letters as GOG has some of them: FOLDER [BLOOD.RFF's size]
game_tree() {
    mkdir -p "$1"
    truncate -s "${2:-9570681}" "$1/BLOOD.RFF"; truncate -s 28552775 "$1/sounds.rff"; truncate -s 7351 "$1/GUI.RFF"
    truncate -s 4096 "$1/surface.dat"; truncate -s 13092 "$1/blood.ini"
    for n in 00 01 02 03 04 05 06 07 08 09 10 11 12 13 14 15 16 17; do truncate -s 1000 "$1/tiles0$n.art"; done
    echo x > "$1/BLOOD.EXE"; echo x > "$1/blood.cfg"
}
addon_tree() {
    truncate -s 4035 "$1/CRYPTIC.INI"; truncate -s 1170729 "$1/CPART07.AR_"; truncate -s 3335444 "$1/CPART15.AR_"
    for n in 01 02 03 04 05 06 07 08 09 SL BB01 BB02 BB03 BB04; do truncate -s 2000 "$1/CP$n.MAP"; done
    truncate -s 3000 "$1/CRYPTIC.SMK"; truncate -s 3000 "$1/CRYPTIC.WAV"
}
# 1 the whole folder, beside another Build game's folder with art files of the same names
mkdir -p "$T/whole/install/Duke"
game_tree "$T/whole/install/Blood"; addon_tree "$T/whole/install/Blood"
truncate -s 5000 "$T/whole/install/Duke/TILES000.ART"; truncate -s 5000 "$T/whole/install/Duke/DUKE3D.GRP"
plan whole blood install
case "$(head1 whole blood)" in "plan: 23 files, "*"complete 1, missing '',"*) ;; *) fail "whole (blood): $(head1 whole blood)";; esac
for f in BLOOD.RFF SOUNDS.RFF GUI.RFF SURFACE.DAT BLOOD.INI TILES000.ART TILES017.ART; do
    ls "$T/whole/blood" | grep -qx "$f" || fail "whole (blood): no $f in the game's folder"
done
[ "$(stat -c %s "$T/whole/blood/TILES000.ART")" = 1000 ] || fail "whole: the other game's art file was taken"
[ -f "$T/whole/install/Duke/TILES000.ART" ] || fail "whole: the other game's art file left its folder"
[ -f "$T/whole/install/Blood/BLOOD.EXE" ] || fail "whole: a file that is not the game's data was taken"
plan whole cryptic install
case "$(head1 whole cryptic)" in "plan: 19 files, "*"complete 1, missing '',"*) ;; *) fail "whole (cryptic): $(head1 whole cryptic)";; esac
for f in CRYPTIC.INI CPART07.AR_ CPART15.AR_ CP01.MAP CPSL.MAP CPBB04.MAP CRYPTIC.SMK CRYPTIC.WAV; do
    ls "$T/whole/blood/cryptic" | grep -qx "$f" || fail "whole (cryptic): no $f in cryptic/"
done
# in place already: nothing to do
plan whole blood; case "$(head1 whole blood)" in "plan: 0 files, "*"complete 1,"*) ;; *) fail "in place (blood): $(head1 whole blood)";; esac
plan whole cryptic; case "$(head1 whole cryptic)" in "plan: 0 files, "*"complete 1,"*) ;; *) fail "in place (cryptic): $(head1 whole cryptic)";; esac
# 2 another version's BLOOD.RFF: nothing is taken, the files stay, and the text says which version is needed
game_tree "$T/older/install/Blood" 9000000
plan older blood install
case "$(head1 older blood)" in *"complete 0, missing 'blood.rff',"*) ;; *) fail "older: $(head1 older blood)";; esac
grep -q "BLOOD.RFF -> " "$T/older.blood.out" && fail "older: the other version's BLOOD.RFF is in the plan"
[ -f "$T/older/install/Blood/BLOOD.RFF" ] && [ -f "$T/older/install/Blood/tiles000.art" ] || fail "older: a file left the install folder"
[ ! -e "$T/older/blood/BLOOD.RFF" ] || fail "older: the file was installed"
grep -q "version 1.21" "$T/older.blood.out" || fail "the text does not say which version is needed"
# 3 the game without the add-on: Blood alone
game_tree "$T/alone/install/Blood"
plan alone blood; case "$(head1 alone blood)" in "plan: 23 files, "*"complete 1,"*) ;; *) fail "alone (blood): $(head1 alone blood)";; esac
plan alone cryptic; case "$(head1 alone cryptic)" in "plan: 0 files, "*"complete 0, missing 'cryptic.ini, "*) ;; *) fail "alone (cryptic): $(head1 alone cryptic)";; esac
# 4 an add-on folder with one art file of another size: not complete
mkdir -p "$T/art/install/Blood"; addon_tree "$T/art/install/Blood"; truncate -s 100 "$T/art/install/Blood/CPART15.AR_"
plan art cryptic
case "$(head1 art cryptic)" in *"complete 0, missing 'cpart15.ar_',"*) ;; *) fail "art: $(head1 art cryptic)";; esac
echo "blood_install: ok"

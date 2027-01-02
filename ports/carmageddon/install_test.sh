#!/bin/bash
# carmageddon/install_test.sh - the host check of Carmageddon's and the Splat Pack's install rules (install.c), on
# made-up files with the real ones' names and the two GENERAL.TXT's sizes (no game data): the installed Max Pack's
# folder gives both games, each DATA folder whole in its own layout, Carmageddon's to DATA/ and its music to MUSIC/,
# the Splat Pack's folder to SPLATPAK/; neither game takes the other's files; the Splat Pack's folder alone gives
# no Carmageddon; a game folder that has the files needs nothing. Status 0 when every plan is as meant.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/carmainst.XXXXXX")
trap 'rm -rf "$T"' EXIT
fail() { echo "carmageddon_install: FAILED: $*"; exit 1; }
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir "$T/tools"
plan() { "$T/insttest" "$T/$1" "$2" carmageddon "$T/tools" ${3:-} > "$T/$1.$2.out" 2>&1 || true; }
head1() { head -n 1 "$T/$1.$2.out"; }
# the Max Pack's two folders, with a few of their files: FOLDER
carma_tree() {
    mkdir -p "$1/CARMA/DATA/RACES" "$1/CARMA/DATA/32X20X8/CARS" "$1/CARMA/MUSIC"
    truncate -s 3976 "$1/CARMA/DATA/GENERAL.TXT"; echo demo > "$1/CARMA/DATA/DEMOFILE.TXT"; echo c > "$1/CARMA/DATA/RACES.TXT"
    echo c > "$1/CARMA/DATA/RACES/CITYA1.TXT"; echo c > "$1/CARMA/DATA/32X20X8/CARS/BLKEAGLE.TXT"
    for n in 2 3 4 5 6 7 8 9; do echo c > "$1/CARMA/MUSIC/Track0$n.ogg"; done
    echo x > "$1/CARMA/CARMA.EXE"
}
splat_tree() {
    mkdir -p "$1/CARSPLAT/DATA/RACES" "$1/CARSPLAT/MUSIC"
    truncate -s 4288 "$1/CARSPLAT/DATA/GENERAL.TXT"; echo s > "$1/CARSPLAT/DATA/RACES.TXT"; echo s > "$1/CARSPLAT/DATA/PATHS.TXT"
    echo s > "$1/CARSPLAT/DATA/RACES/MAYANA1.TXT"
    for n in 2 3 4; do echo s > "$1/CARSPLAT/MUSIC/Track0$n.ogg"; done
    echo x > "$1/CARSPLAT/CARMA.EXE"; echo x > "$1/CARSPLAT/CARMAGV.EXE"
}
is() { [ "$(cat "$1" 2> /dev/null)" = "$2" ] || fail "$3: $1 is not the file meant"; }
# 1 the whole Max Pack
mkdir -p "$T/whole/install/Carmageddon Max Pack"
carma_tree "$T/whole/install/Carmageddon Max Pack"; splat_tree "$T/whole/install/Carmageddon Max Pack"
plan whole carmageddon install
case "$(head1 whole carmageddon)" in *"complete 1, missing '',"*) ;; *) fail "whole (carmageddon): $(head1 whole carmageddon)";; esac
G=$T/whole/carmageddon
[ "$(stat -c %s "$G/DATA/GENERAL.TXT")" = 3976 ] || fail "whole: DATA/GENERAL.TXT is not Carmageddon's"
is "$G/DATA/RACES.TXT" c whole; is "$G/DATA/RACES/CITYA1.TXT" c whole; is "$G/DATA/32X20X8/CARS/BLKEAGLE.TXT" c whole
is "$G/MUSIC/Track02.ogg" c whole; is "$G/MUSIC/Track09.ogg" c whole
[ ! -e "$G/DATA/RACES/MAYANA1.TXT" ] && [ ! -e "$G/DATA/PATHS.TXT" ] || fail "whole: a Splat Pack file is in Carmageddon's DATA"
[ ! -e "$G/SPLATPAK" ] || fail "whole: Carmageddon's install took the Splat Pack"
[ -f "$T/whole/install/Carmageddon Max Pack/CARSPLAT/DATA/GENERAL.TXT" ] || fail "whole: the Splat Pack's files left the install folder"
plan whole splatpack install
case "$(head1 whole splatpack)" in *"complete 1, missing '',"*) ;; *) fail "whole (splatpack): $(head1 whole splatpack)";; esac
[ "$(stat -c %s "$G/SPLATPAK/DATA/GENERAL.TXT")" = 4288 ] || fail "whole: SPLATPAK/DATA/GENERAL.TXT is not the Splat Pack's"
is "$G/SPLATPAK/DATA/RACES/MAYANA1.TXT" s whole; is "$G/SPLATPAK/MUSIC/Track02.ogg" s whole
is "$G/DATA/RACES.TXT" c "after the Splat Pack"; is "$G/MUSIC/Track02.ogg" c "after the Splat Pack"
# in place already: nothing needed
plan whole carmageddon; case "$(head1 whole carmageddon)" in *"complete 1,"*) ;; *) fail "in place (carmageddon): $(head1 whole carmageddon)";; esac
plan whole splatpack; case "$(head1 whole splatpack)" in *"complete 1,"*) ;; *) fail "in place (splatpack): $(head1 whole splatpack)";; esac
# 2 the Splat Pack's folder alone: no Carmageddon, and its files stay
mkdir -p "$T/splat/install"; splat_tree "$T/splat/install"
plan splat carmageddon install
case "$(head1 splat carmageddon)" in *"complete 0, missing 'general.txt'"*) ;; *) fail "splat alone (carmageddon): $(head1 splat carmageddon)";; esac
[ ! -e "$T/splat/carmageddon/DATA/GENERAL.TXT" ] || fail "splat alone: the Splat Pack's GENERAL.TXT was taken as Carmageddon's"
plan splat splatpack; case "$(head1 splat splatpack)" in *"complete 1,"*) ;; *) fail "splat alone (splatpack): $(head1 splat splatpack)";; esac
# 3 Carmageddon's folder alone: no Splat Pack
mkdir -p "$T/carma/install"; carma_tree "$T/carma/install"
plan carma splatpack; case "$(head1 carma splatpack)" in *"complete 0, missing 'general.txt'"*) ;; *) fail "carma alone (splatpack): $(head1 carma splatpack)";; esac
plan carma carmageddon; case "$(head1 carma carmageddon)" in *"complete 1,"*) ;; *) fail "carma alone (carmageddon): $(head1 carma carmageddon)";; esac
grep -q " -> /carmageddon/SPLATPAK" "$T/carma.splatpack.out" && fail "carma alone: Carmageddon's files are in the Splat Pack's plan"
echo "carmageddon_install: ok"

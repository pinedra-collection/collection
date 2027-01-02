#!/bin/bash
# celeste/install_test.sh - the host check of Celeste's install rules (install.c): the plans Config makes for
# itch.io's Linux download's game folder (Celeste.exe of 2572800 bytes beside FNA.dll, taken whole, in
# its own layout), for Steam's Linux build (its Celeste.exe of 2573824 bytes: not taken, it starts only
# with the Steam client), for the Windows version (no FNA.dll: XNA's build, which Mono does not run), for
# the game's files loose in the install folder (which other games share: Celeste's own files alone are taken) and for a game directory that has the game; then the itch.io
# folder's plan runs as Config runs it. The stand-in files are empty or sparse: no game data. Status 0
# when every plan is as meant.
cd "$(dirname "$0")/../config" || exit 1
T=$(mktemp -d "${TMPDIR:-/tmp}/celinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread || { echo "celeste_install: insttest does not build"; exit 1; }
mkdir "$T/tools"
bad=0
plan() { "$T/insttest" "$T/$1" celeste celeste "$T/tools" $2 > "$T/$1.out" 2>&1; }
# complete NAME 0|1: the plan's head says whether the full game is there
complete() {
    head -1 "$T/$1.out" | grep -q "complete $2," && echo "$1: complete $2" || { echo "FAILED: $1: $(head -1 "$T/$1.out")"; bad=1; }
}
# has NAME SRC DST: the plan moves SRC (below the install folder) to DST (below the game's directory)
has() { grep -qxF "  /install/$2 -> /celeste/$3" "$T/$1.out" || { echo "FAILED: $1: no $2 -> $3"; bad=1; }; }
# missing NAME WHAT: the plan names WHAT as missing
missing() { head -1 "$T/$1.out" | grep -q "missing '$2'," || { echo "FAILED: $1: not missing $2: $(head -1 "$T/$1.out")"; bad=1; }; }
# none NAME: the plan takes no file
none() { ! grep -q "^  /install/.* -> " "$T/$1.out" || { echo "FAILED: $1: takes files"; bad=1; }; }
# the game folder of a Linux build, its Celeste.exe of SIZE bytes
game_folder() {
    mkdir -p "$1/Content/Dialog" "$1/lib64"
    truncate -s "$2" "$1/Celeste.exe"
    for f in FNA.dll Celeste.bin.x86_64 Content/Dialog/English.txt lib64/libFNA3D.so.0; do echo x > "$1/$f"; done
}

# 1 itch.io's Linux download's folder: taken whole, in its own layout, into the game's directory
mkdir -p "$T/itch/celeste"; game_folder "$T/itch/install/Celeste" 2572800
plan itch; complete itch 1
has itch Celeste/Celeste.exe Celeste.exe; has itch Celeste/FNA.dll FNA.dll
has itch Celeste/Content/Dialog/English.txt Content/Dialog/English.txt
# 2 Steam's Linux build: not complete, missing Celeste.exe (Config installs only a complete plan)
mkdir -p "$T/steam/celeste"; game_folder "$T/steam/install/Celeste" 2573824
plan steam; complete steam 0; missing steam "Celeste.exe"
# 3 the Windows version: Celeste.exe of the right size, no FNA.dll beside it: not complete
mkdir -p "$T/windows/celeste" "$T/windows/install/Celeste/Content"
truncate -s 2572800 "$T/windows/install/Celeste/Celeste.exe"; echo x > "$T/windows/install/Celeste/Content/x.xnb"
plan windows; complete windows 0; missing windows "Celeste.exe"
# 4 the game folder's files loose in the install folder (which other games share, so not taken whole): not
#   whole: the game's own files and Content are taken, another game's folder beside them is not
mkdir -p "$T/loose/celeste" "$T/loose/install/id1" "$T/loose/install/Other/Content"; game_folder "$T/loose/install" 2572800
echo x > "$T/loose/install/id1/pak0.pak"; echo x > "$T/loose/install/readme.txt"; echo x > "$T/loose/install/Other/Content/x"
plan loose; complete loose 1
has loose Celeste.exe Celeste.exe; has loose FNA.dll FNA.dll; has loose Content/Dialog/English.txt Content/Dialog/English.txt
others() { ! grep -qE '^  /install/(id1|readme|Other|lib64)' "$T/$1.out" || { echo "FAILED: $1: takes others' files"; bad=1; }; }
others loose
#   the same three at the top of a USB drive
mkdir -p "$T/usb/celeste" "$T/usb/install" "$T/media/usb0"; game_folder "$T/media/usb0" 2572800
INST_USB=$T/media/usb plan usb; complete usb 1
# 4b loose, without Content, and the folder without it: missing Content; loose Steam's: missing Celeste.exe
mkdir -p "$T/part/celeste"; game_folder "$T/part/install" 2572800; rm -r "$T/part/install/Content"
plan part; complete part 0; missing part "Content"
mkdir -p "$T/part2/celeste"; game_folder "$T/part2/install/Celeste" 2572800; rm -r "$T/part2/install/Celeste/Content"
plan part2; complete part2 0; missing part2 "Content"
mkdir -p "$T/steam2/celeste"; game_folder "$T/steam2/install" 2573824
plan steam2; complete steam2 0; missing steam2 "Celeste.exe"
# 5 a game directory that has the game: complete, nothing to do
mkdir -p "$T/there/celeste/Content" "$T/there/install"; truncate -s 2572800 "$T/there/celeste/Celeste.exe"
plan there; complete there 1; none there
# 6 the first plan run as Config runs it: the files in their places, Celeste.exe's size kept
plan itch install
tail -1 "$T/itch.out" | grep -qx "state 2, error ''" || { echo "FAILED: the install: $(tail -1 "$T/itch.out")"; bad=1; }
[ "$(stat -c %s "$T/itch/celeste/Celeste.exe" 2> /dev/null)" = 2572800 ] || { echo "FAILED: the install: Celeste.exe"; bad=1; }
[ -f "$T/itch/celeste/Content/Dialog/English.txt" ] || { echo "FAILED: the install: Content/"; bad=1; }
echo "install: $(tail -1 "$T/itch.out")"
# 7 the loose files' plan run: in place, the other games' files still in the install folder
plan loose install
tail -1 "$T/loose.out" | grep -qx "state 2, error ''" || { echo "FAILED: the loose install: $(tail -1 "$T/loose.out")"; bad=1; }
for f in celeste/Celeste.exe celeste/FNA.dll celeste/Content/Dialog/English.txt install/id1/pak0.pak install/readme.txt install/Other/Content/x; do
    [ -f "$T/loose/$f" ] || { echo "FAILED: the loose install: no $f"; bad=1; }
done
[ ! -e "$T/loose/install/Content" ] || { echo "FAILED: the loose install: Content is still there"; bad=1; }
[ $bad = 0 ] && echo "celeste_install: ok" || echo "celeste_install: FAILED"
exit $bad

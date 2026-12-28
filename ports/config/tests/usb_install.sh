#!/bin/bash
# usb_install.sh - game files at the top of a USB drive, on made-up files: they are copied
# and stay, those of the card's install folder are moved; an archive there is unpacked on the card and stays; the
# card's file is taken before the drive's; one drive at two places counts once; what macOS writes beside a file is
# not taken; a disc image's sheet at the folder's top brings its tracks. Status 0 when every case is as expected.
set -eu
cd "$(dirname "$0")/.."
T=$(mktemp -d "${TMPDIR:-/tmp}/usbinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
fail() { echo "usb_install: FAILED: $*"; [ ! -f "$T/plan" ] || cat "$T/plan"; exit 1; }
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
export INST_USB=$T/media/usb
mkdir -p "$T/media" "$T/tools"
# plan CARD GAME [install]
plan() { local c=$1 g=$2; shift 2; mkdir -p "$T/$c/install"; "$T/insttest" "$T/$c" "$g" "$g" "$T/tools" "$@" > "$T/plan" 2>&1 || fail "status $?"; }
has() { grep -q "$1" "$T/plan" || fail "$2"; }
no_stage() { [ ! -e "$T/$1/install/.unpack" ] || fail "$1: the staging folder was left"; }
DF="DARK.GOB SOUNDS.GOB SPRITES.GOB TEXTURES.GOB LFD/AGENTMNU.LFD LFD/MENU.LFD"
df() { local d=$1 f; mkdir -p "$d/LFD"; for f in $DF; do echo "$2 $f" > "$d/$f"; done; }
check_df() { local f; for f in $DF; do grep -qx "${2:-stick} $f" "$1/$f" || fail "$1/$f"; done; }

# no USB drive, and one without a game
mkdir -p "$T/media/usb3/games"
plan none darkforces
has "plan: 0 files" "no drive"

# a folder on a drive, which is mounted at a second place as well
U=$T/media/usb1
df "$U/Dark Forces" stick
echo junk > "$U/Dark Forces/._DARK.GOB"; echo x > "$U/Dark Forces/README.TXT"
ln -s usb1 "$T/media/usb4"
plan loose darkforces
has "plan: 6 files" "one drive at two places"
has "^from a USB drive: 6" "the count of the drive's files"
plan loose darkforces install
has "^state 2" "loose: the end"
check_df "$T/loose/darkforces"; check_df "$U/Dark Forces"
no_stage loose
plan loose darkforces
has "plan: 0 files.*complete 1" "in place already"

# not from MiSTer's folders, a folder of the card's games/ (but for a game's of ours), or one with thousands of files
F=$T/folders; mkdir -p "$F/games/OtherCore" "$F/games/darkforces" "$F/pinedra"
rm "$T/media/usb4"; mv "$U/Dark Forces" "$T/df"
for d in games PSX saturn _Computer .Trash-0 OtherCore; do
    mv "$T/df" "$U/$d"; plan folders/pinedra darkforces; has "plan: 0 files" "taken from $d"; mv "$U/$d" "$T/df"
done
mkdir "$T/df/many"; (cd "$T/df/many" && seq 4000 | xargs touch)
mv "$T/df" "$U/Dark Forces"; plan folders/pinedra darkforces; has "plan: 0 files" "taken from a folder with thousands of files"
rm -r "$U/Dark Forces/many"; mv "$U/Dark Forces" "$U/darkforces"
plan folders/pinedra darkforces; has "plan: 6 files" "a folder with the game's name"
mv "$U/darkforces" "$U/Dark Forces"
# the files themselves at the top, beside a console's folder
mkdir "$U/Saturn"; mv "$U/Dark Forces"/* "$U/"
plan top darkforces install; check_df "$T/top/darkforces"; check_df "$U"
mkdir -p "$U/Dark Forces"; for f in *.GOB LFD; do mv "$U"/$f "$U/Dark Forces/"; done; ln -s usb1 "$T/media/usb4"

# the card's file first, and moved; the rest from the drive
mkdir -p "$T/both/install"; echo "card DARK.GOB" > "$T/both/install/DARK.GOB"
plan both darkforces install
has "^from a USB drive: 5" "both: the count"
grep -qx "card DARK.GOB" "$T/both/darkforces/DARK.GOB" || fail "both: the card's file was not taken"
[ ! -e "$T/both/install/DARK.GOB" ] || fail "both: the card's file was not moved"
check_df "$U/Dark Forces"

# an archive on the drive: unpacked on the card, and it stays
rm -r "$T/media/usb4" "$U/Dark Forces" "$U/Saturn"
cat > "$T/tools/7zr" <<'EOF'
#!/bin/bash
F="DARK.GOB SOUNDS.GOB SPRITES.GOB TEXTURES.GOB LFD/AGENTMNU.LFD LFD/MENU.LFD"
if [ "$1" = l ]; then for f in $F; do printf 'Path = %s\nSize = 20\n\n' "$f"; done; exit; fi
for a in "$@"; do case $a in -o*) o=${a#-o} ;; esac; done
echo "$o" > "${0%/*}/where"
for f in $F; do mkdir -p "$o/$(dirname "$f")"; echo "stick $f" > "$o/$f"; done
EOF
chmod +x "$T/tools/7zr"
echo archive > "$U/df.7z"
plan arch darkforces install
has "^state 2" "archive: the end"
check_df "$T/arch/darkforces"
[ -f "$U/df.7z" ] || fail "the drive's archive was deleted"
case "$(cat "$T/tools/where")" in "$T/arch/install/.unpack/"*) ;; *) fail "unpacked at $(cat "$T/tools/where")" ;; esac
no_stage arch
# the same from the card: deleted, as before
rm "$U/df.7z"; mkdir -p "$T/card/install"; echo archive > "$T/card/install/df.7z"
plan card darkforces install
check_df "$T/card/darkforces"
[ ! -e "$T/card/install/df.7z" ] || fail "the card's archive was left"

# a disc image's sheet at the folder's top, with its tracks
printf '3\n1 0 4 2352 track01.bin 0\n2 600 0 2352 track02.raw 0\n3 45000 4 2352 track03.bin 0\n' > "$U/Crazy Taxi.gdi"
touch "$U/track01.bin" "$U/track02.raw" "$U/track03.bin" "$U/._Crazy Taxi.gdi"
plan disc crazytaxi install
for f in "Crazy Taxi.gdi" track01.bin track02.raw track03.bin; do
    [ -f "$T/disc/crazytaxi/dc/disc/$f" ] && [ -f "$U/$f" ] || fail "disc: $f"
done
[ ! -e "$T/disc/crazytaxi/dc/disc/._Crazy Taxi.gdi" ] || fail "disc: macOS's file was taken"
echo "usb_install: ok"

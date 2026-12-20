#!/bin/bash
# pinedra_engine.py's pinned program (a game whose program is its own repository's release: source.txt "URL SHA256
# SIZE unpack"), on a made-up tree and package: unpacked into the game's folder with its list, Pinedra's own file of
# the same name kept, nothing done the second time, a package of another SHA-256 refused, and a newer package's
# files in place of the older one's.
set -eu
cd "$(dirname "$0")/../../launcher"
T=$(mktemp -d "${TMPDIR:-/tmp}/pinned.XXXXXX")
trap 'rm -rf "$T"' EXIT
G=$T/pinedra/game
mkdir -p "$G" "$T/p1" "$T/p2"
echo "Pinedra's" > "$G/run.sh"
echo one > "$T/p1/program"; echo data > "$T/p1/extra.bin"; echo "the package's" > "$T/p1/run.sh"
echo two > "$T/p2/program"
pack() { tar -C "$1" -czf "$2" .; }
pack "$T/p1" "$T/one.tar.gz"
pack "$T/p2" "$T/two.tar.gz"
pin() { echo "file://$1 $(sha256sum "$1" | cut -d' ' -f1) $(wc -c < "$1") unpack" > "$G/source.txt"; }
run() { PND_FAT=$T PYTHONDONTWRITEBYTECODE=1 python3 -c 'import pinedra_engine as e; e.pinned("game")'; }
pin "$T/one.tar.gz"
run > "$T/out"
grep -q "^files 1 1 " "$T/out"
[ "$(cat "$G/program")" = one ] && [ -f "$G/extra.bin" ]
[ "$(cat "$G/run.sh")" = "Pinedra's" ]
[ "$(sed -n 1p "$G/pinned.txt")" = "$(sha256sum "$T/one.tar.gz" | cut -d' ' -f1)" ]
grep -qx program "$G/pinned.txt" && grep -qx extra.bin "$G/pinned.txt" && ! grep -qx run.sh "$G/pinned.txt"
[ ! -e "$G/pinned.download" ]
[ -z "$(run)" ]                                 # the same pin again: nothing to do, nothing said
# a pin of another SHA-256 whose address gives a file that is not it
echo "file://$T/one.tar.gz $(sha256sum "$T/two.tar.gz" | cut -d' ' -f1) $(wc -c < "$T/one.tar.gz") unpack" > "$G/source.txt"
if run > "$T/out"; then exit 1; fi
grep -q "^error " "$T/out"
[ "$(cat "$G/program")" = one ]
# the next release: its program, and the older one's other file gone
pin "$T/two.tar.gz"
run > /dev/null
[ "$(cat "$G/program")" = two ] && [ ! -e "$G/extra.bin" ]
! grep -qx extra.bin "$G/pinned.txt"
# a folder without such a pin is left alone
echo "https://example.invalid/x.tar.gz 00 1" > "$G/source.txt"
[ -z "$(run)" ]

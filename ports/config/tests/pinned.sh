#!/bin/bash
# pinedra_engine.py's pinned program (a game whose program is its own repository's release: source.txt "URL SHA256
# SIZE unpack"), on a made-up tree and package: unpacked into the game's folder with its list, the release's own file
# of the same name kept, nothing done the second time, a package of another SHA-256 refused, a newer package's files
# in place of the older one's, and an unpacking that was cut short made whole by the next run.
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
# an unpacking that was cut short before its list was written: every file there, no list
pin "$T/one.tar.gz"
run > /dev/null
rm "$G/pinned.txt"
run > /dev/null
grep -qx program "$G/pinned.txt" && grep -qx extra.bin "$G/pinned.txt"
[ "$(cat "$G/program")" = one ]
# cut short earlier: some files there, no list
rm "$G/pinned.txt" "$G/extra.bin"
run > /dev/null
grep -qx program "$G/pinned.txt" && grep -qx extra.bin "$G/pinned.txt" && [ -f "$G/extra.bin" ]
# the same state and the next release's pin: its program arrives
rm "$G/pinned.txt"
pin "$T/two.tar.gz"
run > /dev/null
[ "$(cat "$G/program")" = two ]
grep -qx program "$G/pinned.txt"
# a file the release lists for the folder (pinedra/FILES) is its own, whatever the package holds
echo "pinedra/game/extra.bin" > "$T/pinedra/FILES"
echo "the release's" > "$G/extra.bin"
rm "$G/pinned.txt"
pin "$T/one.tar.gz"
run > /dev/null
[ "$(cat "$G/extra.bin")" = "the release's" ] && ! grep -qx extra.bin "$G/pinned.txt"
[ "$(cat "$G/run.sh")" = "Pinedra's" ]
# an address that gives more than the size named is not read to its end
echo "file://$T/one.tar.gz $(sha256sum "$T/one.tar.gz" | cut -d' ' -f1) 10 unpack" > "$G/source.txt"
rm "$G/pinned.txt"
if run > "$T/out"; then exit 1; fi
grep -q "^error " "$T/out"
[ ! -e "$G/pinned.download" ]
# two packages, each into a folder of its own, whose files may have the same names
rm -f "$T/pinedra/FILES" "$G/pinned.txt" "$G/program" "$G/extra.bin"
line() { echo "file://$1 $(sha256sum "$1" | cut -d' ' -f1) $(wc -c < "$1") unpack $2"; }
{ line "$T/one.tar.gz" first; line "$T/two.tar.gz" second; } > "$G/source.txt"
run > "$T/out"
grep -q "^files 2 2 " "$T/out"
[ "$(cat "$G/first/program")" = one ] && [ "$(cat "$G/second/program")" = two ] && [ -f "$G/first/extra.bin" ]
[ "$(cat "$G/first/run.sh")" = "the package's" ]     # run.sh in a folder below is not the release's own
[ "$(sed -n 1p "$G/pinned.txt")" = "$(sha256sum "$T/one.tar.gz" | cut -d' ' -f1)+$(sha256sum "$T/two.tar.gz" | cut -d' ' -f1)" ]
grep -qx first/program "$G/pinned.txt" && grep -qx second/program "$G/pinned.txt"
[ -z "$(run)" ]
# one of the two replaced by a newer one: both are looked at again, the list is the new pair's
pack "$T/p1" "$T/three.tar.gz"
{ line "$T/one.tar.gz" first; line "$T/three.tar.gz" second; } > "$G/source.txt"
run > /dev/null
[ "$(cat "$G/second/program")" = one ] && grep -qx second/extra.bin "$G/pinned.txt"
# a folder's name that is not one
echo "file://$T/one.tar.gz $(sha256sum "$T/one.tar.gz" | cut -d' ' -f1) $(wc -c < "$T/one.tar.gz") unpack ../out" > "$G/source.txt"
if run > "$T/out"; then exit 1; fi
grep -q "^error " "$T/out"
# a folder without such a pin is left alone
echo "https://example.invalid/x.tar.gz 00 1" > "$G/source.txt"
[ -z "$(run)" ]
# the command the daemon runs for a new pin on a card that has the game: the programs alone, "ok" at its end, and
# nothing but "ok" where they are there already. One at a time for a folder: a second run waits for the lock
G=$T/pinedra/game
rm -rf "$G"
mkdir -p "$G"
echo "Pinedra's" > "$G/run.sh"
cmd() { PND_FAT=$T PYTHONDONTWRITEBYTECODE=1 python3 pinedra_engine.py pinned "$@"; }
pin "$T/one.tar.gz"
cmd game > "$T/out"
[ "$(tail -n 1 "$T/out")" = ok ] && [ "$(cat "$G/program")" = one ]
pin "$T/two.tar.gz"
cmd game > "$T/out"
[ "$(tail -n 1 "$T/out")" = ok ] && [ "$(cat "$G/program")" = two ] && [ ! -e "$G/extra.bin" ]
[ "$(cmd game)" = ok ]
[ -e /tmp/pinedra_pinned.game.lock ]
if cmd ../game > "$T/out"; then exit 1; fi
grep -q "^error " "$T/out"
if cmd > /dev/null 2>&1; then exit 1; fi
pin "$T/one.tar.gz"
( flock 8; sleep 1.5 ) 8> /tmp/pinedra_pinned.game.lock &
sleep 0.3
t0=$(date +%s%N)
cmd game > "$T/out"
t1=$(date +%s%N)
wait
[ "$(tail -n 1 "$T/out")" = ok ] && [ "$(cat "$G/program")" = one ]
[ $(( (t1 - t0) / 1000000 )) -ge 900 ]          # it waited for the lock's holder
rm -f /tmp/pinedra_pinned.game.lock
# Pinedra Collection leaves while a program is on its way (SIGTERM to the command, its bgu_stop): the fetch ends
# where nothing is half done. A download is dropped at once: "stopped", status 0, no file of it left, the programs
# and the list of the pin before as they were. (The address is a pipe nobody writes to: a download that hangs)
sha() { sha256sum "$1" | cut -d' ' -f1; }
size() { wc -c < "$1" | tr -d ' '; }
wait_for() { for _ in $(seq 200); do if "$@"; then return 0; fi; sleep 0.05; done; echo "pinned: waited in vain for: $*"; exit 1; }
said() { grep -q "$1" "$T/out"; }
whole() { [ "$(size "$G/pinned.download" 2> /dev/null)" = "$(size "$1")" ]; }
rm -rf "$G"; mkdir -p "$G"; echo "Pinedra's" > "$G/run.sh"
pin "$T/one.tar.gz"
cmd game > /dev/null
mkfifo "$T/slow"
echo "file://$T/slow $(sha "$T/two.tar.gz") $(size "$T/two.tar.gz") unpack" > "$G/source.txt"
PND_FAT=$T PYTHONDONTWRITEBYTECODE=1 python3 pinedra_engine.py pinned game > "$T/out" &
p=$!
wait_for said "^files 0 1 "
sleep 0.2
kill -TERM $p
wait $p
[ "$(tail -n 1 "$T/out")" = stopped ] && [ ! -e "$G/pinned.download" ]
[ "$(cat "$G/program")" = one ] && [ "$(sed -n 1p "$G/pinned.txt")" = "$(sha "$T/one.tar.gz")" ]
# while the last package is being unpacked: finished whole, the list written, "ok". (The file being written is a
# pipe nobody reads yet: an unpacking that takes its time)
pin "$T/two.tar.gz"
mkfifo "$G/program.new"
PND_FAT=$T PYTHONDONTWRITEBYTECODE=1 python3 pinedra_engine.py pinned game > "$T/out" &
p=$!
wait_for whole "$T/two.tar.gz"
sleep 0.3
kill -TERM $p
sleep 0.3
kill -0 $p                                      # still at it
cat "$G/program.new" > "$T/got" &
wait $p
wait
[ "$(tail -n 1 "$T/out")" = ok ] && [ "$(cat "$T/got")" = two ] && [ ! -e "$G/pinned.download" ]
[ "$(sed -n 1p "$G/pinned.txt")" = "$(sha "$T/two.tar.gz")" ]
# while the first of two packages is being unpacked: that one finished, the second not fetched, no list, "stopped".
# The next run brings both
rm -rf "$G"; mkdir -p "$G/first"; echo "Pinedra's" > "$G/run.sh"
{ line "$T/two.tar.gz" first; line "$T/one.tar.gz" second; } > "$G/source.txt"
mkfifo "$G/first/program.new"
PND_FAT=$T PYTHONDONTWRITEBYTECODE=1 python3 pinedra_engine.py pinned game > "$T/out" &
p=$!
wait_for whole "$T/two.tar.gz"
sleep 0.3
kill -TERM $p
sleep 0.3
kill -0 $p
cat "$G/first/program.new" > "$T/got" &
wait $p
wait
[ "$(tail -n 1 "$T/out")" = stopped ] && [ "$(cat "$T/got")" = two ]
[ ! -e "$G/second" ] && [ ! -e "$G/pinned.txt" ] && [ ! -e "$G/pinned.download" ]
rm -f "$G/first/program"
cmd game > "$T/out"
[ "$(tail -n 1 "$T/out")" = ok ] && [ "$(cat "$G/first/program")" = two ] && [ "$(cat "$G/second/program")" = one ]
# an install's own fetch of the programs (pinned as install calls it) is not ended this way
grep -q '^        pinned(d, stoppable=True)$' pinedra_engine.py && [ "$(grep -c 'stoppable=True' pinedra_engine.py)" = 1 ]
rm -f /tmp/pinedra_pinned.game.lock
echo "pinned: ok"

#!/bin/bash
# pins.sh - the daemon's fetch of a new pin (ports/launcher/pinedrad.sh: pins_due, pins_here, pins_fetch, pins_go,
# pins_wait) on a made-up card. The functions are taken out of the daemon's file and run with a core name, a
# cores table's answer, a log and a python3 made up here. Status 0 when every case does what is expected.
set -u
D=$(cd "$(dirname "$0")/../../launcher" && pwd)
for f in pins_due pins_here pins_lock pins_fetch pins_go pins_wait; do
    eval "$(sed -n "/^$f() {/,/^}\$/p" "$D/pinedrad.sh")"
    declare -F $f > /dev/null || { echo "$f: not found in pinedrad.sh"; exit 1; }
done
T=$(mktemp -d "${TMPDIR:-/tmp}/pins.XXXXXX")
trap 'rm -rf "$T"; rm -f /tmp/pinedra_pinned.pinstest.lock /tmp/pinedra_pins.pinstest.lock /tmp/pinedra_pins.crazytaxi.lock /tmp/pinedra_pins.one.lock /tmp/pinedra_pins.two.lock' EXIT
PND=$T/pinedra
mkdir -p "$PND" "$T/bin"
: > "$PND/pinedra_engine.py"
A=aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
B=bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb
C=cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc
# folder NAME "SOURCE LINES" "PINNED'S FIRST LINE" (- : no such file)
folder() {
    mkdir -p "$PND/$1"
    rm -f "$PND/$1/source.txt" "$PND/$1/pinned.txt"
    [ "$2" = - ] || printf '%b' "$2" > "$PND/$1/source.txt"
    [ "$3" = - ] || printf '%b' "$3" > "$PND/$1/pinned.txt"
}
fail=0
ok() { echo "ok    $1"; }
bad() { echo "FAIL  $1"; fail=1; }
is() { if [ "$2" = "$3" ]; then ok "$1"; else bad "$1: \"$2\", expected \"$3\""; fi; }

# ---- which folders have programs of another pin than the one named
folder same    "https://x/a.tar.gz $A 10 unpack\n"                                  "$A\nprogram\n"
folder older   "https://x/b.tar.gz $B 10 unpack\n"                                  "$A\nprogram\n"
folder two     "https://x/a.tar.gz $A 10 unpack arcade\nhttps://x/b.tar.gz $B 9 unpack dc\n" "$A+$B\narcade/p\ndc/p\n"
folder twoold  "https://x/a.tar.gz $A 10 unpack arcade\nhttps://x/c.tar.gz $C 9 unpack dc\n" "$A+$B\narcade/p\ndc/p\n"
folder upper   "https://x/a.tar.gz ${A^^} 10 unpack\n"                              "$A\nprogram\n"
folder crlf    "https://x/a.tar.gz $A 10 unpack\n"                                  "$A\r\nprogram\r\n"
folder fresh   "https://x/a.tar.gz $A 10 unpack\n"                                  -
folder empty   "https://x/b.tar.gz $B 10 unpack\n"                                  ""
folder nopin   "https://x/a.zip $A 10\n"                                            "$B\nprogram\n"
folder setup   "https://x/a.zip $A 10 setup.sh FAT\n"                               "$B\nprogram\n"
folder nosrc   -                                                                     "$A\nprogram\n"
is "the folders with programs of another pin" "$(pins_due | sort | tr '\n' ' ')" "older twoold "
folder older   "https://x/b.tar.gz $B 10 unpack\n"                                  "$B\nprogram\n"
folder twoold  "https://x/a.tar.gz $A 10 unpack arcade\nhttps://x/c.tar.gz $C 9 unpack dc\n" "$A+$C\narcade/p\ndc/p\n"
is "none once their pins are the ones unpacked" "$(pins_due)" ""
rm -rf "$PND"/*/
is "a card without such a game" "$(pins_due)" ""

# ---- where it may run
NAME=MENU
corename() { echo "$NAME"; }
lookup() {      # as the daemon's: NAME|DIR|SCRIPT for a name of cores.txt
    case "$1" in
    "Pinedra Collection") echo "Pinedra Collection|config|run" ;;
    "p_Crazy Taxi") echo "p_Crazy Taxi|crazytaxi|run" ;;
    "p_Quake") echo "p_Quake|quake|run" ;;
    *) return 1 ;;
    esac
}
here() { NAME=$1; if pins_here; then echo yes; else echo no; fi; }
is "MiSTer's menu" "$(here MENU)" yes
is "Pinedra Collection" "$(here "Pinedra Collection")" yes
is "a game of Pinedra's" "$(here p_Quake)" no
is "the game itself" "$(here "p_Crazy Taxi")" no
is "another system's core" "$(here SNES)" no
is "no core name" "$(here "")" no

# ---- the fetch: a python3 made up here answers as the engine does, by a plan a line a call
cat > "$T/bin/python3" <<'PY'
#!/bin/bash
echo "$*" >> "$PINS_CALLS"
if flock -n "/tmp/pinedra_pins.$3.lock" true 2> /dev/null; then echo free >> "$PINS_LOCKS"; else echo held >> "$PINS_LOCKS"; fi
n=$(wc -l < "$PINS_CALLS")
a=$(sed -n "${n}p" "$PINS_PLAN" 2> /dev/null)
case "$a" in
down) echo "phase 3"; echo "error the game's program could not be downloaded, is the MiSTer online? (made up)"; exit 1 ;;
other) echo "error the game's program as downloaded is not the one this release names"; exit 1 ;;
game) echo "$PINS_GAME" > "$PINS_NAMEFILE"; echo "error the game's program could not be downloaded, is the MiSTer online? (made up)"; exit 1 ;;
*) echo "phase 3"; echo "files 1 1 10 10"; echo ok ;;
esac
PY
chmod +x "$T/bin/python3"
PATH=$T/bin:$PATH
export PINS_CALLS=$T/calls PINS_PLAN=$T/plan PINS_NAMEFILE=$T/name PINS_GAME="p_Quake" PINS_LOCKS=$T/locks
LOGF=$T/log
log() { echo "$*" >> "$LOGF"; }
slept=0
sleep() { slept=$(( slept + ${1%.*} )); }      # (the 20 s between tries: counted, not waited)
corename() { cat "$T/name"; }
plan() { : > "$T/calls"; : > "$T/locks"; : > "$LOGF"; printf '%b' "$1" > "$T/plan"; echo MENU > "$T/name"; slept=0; }
calls() { wc -l < "$T/calls" | tr -d ' '; }

plan ""
pins_fetch crazytaxi
is "a fetch that goes well: one run of the engine" "$(calls) $(cat "$T/calls")" "1 $PND/pinedra_engine.py pinned crazytaxi"
grep -q "crazytaxi: the programs of its new pin are in place" "$LOGF" && ok "and the log says so" || bad "the log: $(cat "$LOGF")"
is "the daemon's lock is held while the engine runs, and free after" "$(cat "$T/locks") $(flock -n /tmp/pinedra_pins.crazytaxi.lock echo free)" "held free"
plan "down\ndown\n"
pins_fetch crazytaxi
is "no network twice, then it goes: three runs, two waits" "$(calls) $slept" "3 40"
plan "down\ndown\ndown\n"
pins_fetch crazytaxi
is "no network three times: it gives up, without a third wait" "$(calls) $slept" "3 40"
grep -q "try 3 of 3" "$LOGF" && ok "the log names the tries and the reason" || bad "the log: $(cat "$LOGF")"
plan "other\n"
pins_fetch crazytaxi
is "a package that is not the one named: not tried again" "$(calls) $slept" "1 0"
plan "game\n"
pins_fetch crazytaxi
is "a game loaded during the first try: no second try" "$(calls) $slept" "1 20"
grep -q "wait (a game or another core is loaded)" "$LOGF" && ok "the log says that it waits" || bad "the log: $(cat "$LOGF")"
plan "down\n\n"
pins_fetch one two
is "two folders: the second is fetched after the first" "$(tr '\n' ' ' < "$T/calls")" "$PND/pinedra_engine.py pinned one $PND/pinedra_engine.py pinned one $PND/pinedra_engine.py pinned two "
echo p_Quake > "$T/name"; : > "$T/calls"
pins_fetch crazytaxi
is "a game loaded before it began: the engine is not run" "$(calls)" 0

# ---- pins_go: one fetch at a time, only where it may run, only with something to fetch
pins_pid=
folder crazytaxi "https://x/b.tar.gz $B 10 unpack\n" "$A\narcade/crzytaxi\n"
plan ""
pins_go; wait
is "the menu and a folder with an older pin: fetched" "$(calls)" 1
grep -q "a new pin for crazytaxi" "$LOGF" && ok "the log names the folder" || bad "the log: $(cat "$LOGF")"
plan ""; echo p_Quake > "$T/name"
pins_go; wait
is "a game loaded: nothing" "$(calls)" 0
plan ""; echo "Pinedra Collection" > "$T/name"
pins_go; wait
is "Pinedra Collection loaded: fetched" "$(calls)" 1
plan ""
/bin/sleep 3 & pins_pid=$!
pins_go
is "a fetch still under way: no second one" "$(calls)" 0
kill $pins_pid 2> /dev/null; wait 2> /dev/null; pins_pid=
folder crazytaxi "https://x/b.tar.gz $B 10 unpack\n" "$B\narcade/crzytaxi\n"
plan ""
pins_go; wait
is "the pin unpacked is the one named: nothing" "$(calls)" 0
rm "$PND/pinedra_engine.py"
folder crazytaxi "https://x/b.tar.gz $B 10 unpack\n" "$A\narcade/crzytaxi\n"
plan ""
pins_go; wait
is "no engine on the card: nothing" "$(calls)" 0

# ---- a game's start waits for a fetch of its folder
unset -f sleep
L=/tmp/pinedra_pinned.pinstest.lock
rm -f "$L"; : > "$LOGF"
t0=$(date +%s%N); pins_wait pinstest; t1=$(date +%s%N)
is "no fetch ever ran for the folder: no wait" "$(( (t1 - t0) / 1000000 < 300 )) $(wc -c < "$LOGF" | tr -d ' ')" "1 0"
: > "$L"
t0=$(date +%s%N); pins_wait pinstest; t1=$(date +%s%N)
is "a lock nobody holds: no wait, no line" "$(( (t1 - t0) / 1000000 < 300 )) $(wc -c < "$LOGF" | tr -d ' ')" "1 0"
( flock 8; /bin/sleep 1.2 ) 8> "$L" &
/bin/sleep 0.3
t0=$(date +%s%N); pins_wait pinstest; t1=$(date +%s%N)
wait
is "the engine at work (its lock): the start waits for its end" "$(( (t1 - t0) / 1000000 >= 600 ))" 1
grep -q "pinstest: its programs are being fetched, the start waits" "$LOGF" && ok "and the log says so" || bad "the log: $(cat "$LOGF")"
# the daemon's own lock, held from before the engine is up; then the engine's: one line, both waited for
: > "$LOGF"
O=/tmp/pinedra_pins.pinstest.lock
( flock 8; /bin/sleep 1.0 ) 8> "$O" &
( /bin/sleep 0.7; flock 8; /bin/sleep 1.0 ) 8> "$L" &
/bin/sleep 0.3
t0=$(date +%s%N); pins_wait pinstest; t1=$(date +%s%N)
wait
is "the daemon's lock, then the engine's: the start waits for both" "$(( (t1 - t0) / 1000000 >= 1200 )) $(grep -c "the start waits" "$LOGF")" "1 1"

# ---- where the daemon calls them
grep -q '^        pins_wait "\$dir"$' "$D/pinedrad.sh" && ok "run_game waits before the program" || bad "run_game does not call pins_wait"
[ "$(grep -c '^pins_go$' "$D/pinedrad.sh")" = 1 ] && [ "$(grep -c '^    pins_go$' "$D/pinedrad.sh")" = 1 ] \
    && ok "pins_go at the daemon's start and after every core load" || bad "pins_go's calls"
exit $fail

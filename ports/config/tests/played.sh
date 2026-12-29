#!/bin/bash
# played.sh - the playing time the daemon counts (ports/launcher/pinedrad.sh: played_go, played_tick, played_stop, taken
# out of the daemon's file), with a made up time since the boot. Status 0 when every case ends as expected.
set -u
D=$(cd "$(dirname "$0")/../../launcher" && pwd)
T=$(mktemp -d "${TMPDIR:-/tmp}/played.XXXXXX")
trap 'rm -rf "$T"' EXIT
for f in played_add played_tick played_go; do
    eval "$(sed -n "/^$f() {/,/^}\$/p" "$D/pinedrad.sh")"
    declare -F $f > /dev/null || { echo "$f: not found in pinedrad.sh"; exit 1; }
done
eval "$(grep '^played_stop() {' "$D/pinedrad.sh")"
PND=$T/pnd UPTIME=$T/uptime play_of='' play_t=0 play_put=0
fail=0
at() { echo "$1.37 99.0" > "$UPTIME"; }
is() {                                  # is WANT TEXT: the file, its lines joined
    local got
    got=$(cat "$PND/settings/played" 2> /dev/null | tr '\n' ';')
    if [ "$got" = "$1" ]; then echo "ok      $2"; else echo "FAILED  $2: '$got', expected '$1'"; fail=1; fi
}
at 100; played_go "p_Quake|quake|run"
at 130; played_go "p_Quake|quake|run"; played_go ""
is "" "half a minute does not count"
at 200; played_go "p_Quake|quake|run"
at 204; played_go "p_Quake|quake|run"
at 450; played_tick
is "" "not written before 5 minutes"
at 501; played_tick; played_tick
is "quake run 301;" "written after 5 minutes, once"
at 561; played_go "Pinedra Collection|config|run"
is "quake run 361;" "the rest at its end, from the first of the load's two events on"
at 900; played_tick; played_stop
is "quake run 361;" "Pinedra Collection does not count"
at 1000; played_go "MVC2 Pinedra|mvc2|main"
at 1100; played_go "p_Abuse|abuse|run|pinedra/es2core/Pinedra ES2"
is "quake run 361;mvc2 main 100;" "from one game straight to another"
at 1200; played_go "p_Mine|-|games/mine/run.sh"
is "quake run 361;mvc2 main 100;abuse run 100;" "a game with a core of its own, then a program of others"
at 1300; played_go "p_Quake|quake|run"
at 1400; played_stop
is "quake run 461;mvc2 main 100;abuse run 100;" "added to what was there"
printf 'quake run 0090\nbroken\nabuse run x\n' > "$PND/settings/played"
at 1500; played_go "p_Quake|quake|run"
at 1600; played_stop
is "quake run 190;" "a damaged file"
[ ! -e "$PND/settings/played.new" ] || { echo "FAILED  a file left behind"; fail=1; }
exit $fail

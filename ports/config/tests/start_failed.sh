#!/bin/bash
# start_failed.sh - the daemon's error screen for a game that failed on a core of its own (ports/launcher/pinedrad.sh:
# failed_keep at the game's end, failed_show at the load of Pinedra Collection's core that follows). The functions
# are taken out of the daemon's file. Pinedra Collection's start script is one made up here, which notes how it was
# called and ends with the status a case asks for. Status 0 when every case ends as expected.
set -u
D=$(cd "$(dirname "$0")/../../launcher" && pwd)
T=$(mktemp -d "${TMPDIR:-/tmp}/start-failed.XXXXXX")
trap 'rm -rf "$T"' EXIT
for f in failed_keep failed_show; do
    eval "$(sed -n "/^$f() {/,/^}\$/p" "$D/pinedrad.sh")"
    declare -F $f > /dev/null || { echo "$f: not found in pinedrad.sh"; exit 1; }
done
PND=$T/pnd MENU=/media/fat/menu.rbf FAILED=$T/failed FAILED_FROM=$T/launch.log
mkdir -p "$PND/config"
cat > "$PND/config/run.sh" << SH
#!/bin/sh
printf '%s\n' "\$@" > "$T/called"
[ -f "\$4" ] && cp "\$4" "$T/shown"
echo "the screen's own line"
exit \$(cat "$T/ends")
SH
chmod +x "$PND/config/run.sh"
log() { echo "$*" >> "$T/log"; }
mister_cmd() { echo "$1" >> "$T/cmd"; }
corename() { cat "$T/core"; }

fail=0
fresh() {
    rm -f "$T/called" "$T/shown" "$T/cmd" "$T/log" "$FAILED" "$FAILED.log"
    seq 1 100 | sed 's/^/line /' > "$FAILED_FROM"
    echo "this is not the European release" >> "$FAILED_FROM"
    echo 0 > "$T/ends"
    echo "Pinedra Collection" > "$T/core"
}
want() {                                # want EXPECTED GOT TEXT
    if [ "$1" = "$2" ]; then echo "ok      $3"; else echo "FAILED  $3: expected '$1', got '$2'"; fail=1; fi
}

fresh
failed_show "Pinedra Collection"
want "0 no" "$? $([ -f "$T/called" ] && echo yes || echo no)" "no note: Pinedra Collection starts, no screen"

fresh
failed_keep "p_Crazy Taxi" 1 collection
failed_show "Pinedra Collection"
want 0 $? "from Pinedra Collection: it starts after the screen"
want "--error|p_Crazy Taxi|1|$FAILED.log|" "$(tr '\n' '|' < "$T/called")" "the screen is asked for the game, its status and the kept log"
want "this is not the European release" "$(tail -n 1 "$T/shown")" "the kept log ends with the game's last line"
want 40 "$(wc -l < "$T/shown" | tr -d ' ')" "the kept log is the last 40 lines"
want "the screen's own line" "$(tail -n 1 "$FAILED_FROM")" "the screen's own lines go to the log, after the game's"
want no "$([ -f "$FAILED" ] && echo yes || echo no)" "the note is gone once shown"
want no "$([ -f "$T/cmd" ] && echo yes || echo no)" "nothing is loaded"

fresh
at=$(stat -c %s "$FAILED_FROM")
printf 'expect 18\nnaomi.zip is not there\n' >> "$FAILED_FROM"
failed_keep "p_Crazy Taxi" 1 collection "$at"
want "expect 18|naomi.zip is not there|" "$(tr '\n' '|' < "$FAILED.log")" "with the log's size at the start: this start's lines alone"
failed_keep "p_Crazy Taxi" 1 collection 99999999
want 40 "$(wc -l < "$FAILED.log" | tr -d ' ')" "a size past the log's end (the log was made anew): its last 40 lines"
seq 1 60 >> "$FAILED_FROM"
failed_keep "p_Crazy Taxi" 1 collection "$at"
want "40 60" "$(wc -l < "$FAILED.log" | tr -d ' ') $(tail -n 1 "$FAILED.log")" "a start that wrote more: its last 40 lines"

fresh
failed_keep "p_Crazy Taxi" 139 menu
failed_show "Pinedra Collection"
want "1 load_core $MENU" "$? $(cat "$T/cmd" 2> /dev/null)" "started from MiSTer's menu: the menu after the screen, no Pinedra Collection"
want 139 "$(sed -n 3p "$T/called")" "a signal's status is passed as it is"

fresh
failed_keep "p_Crazy Taxi" 1 collection
echo 75 > "$T/ends"
failed_show "Pinedra Collection"
want "1 no" "$? $([ -f "$T/cmd" ] && echo yes || echo no)" "the screen's core went away: nothing more"

fresh
failed_keep "p_Crazy Taxi" 1 menu
echo MENU > "$T/core"
failed_show "Pinedra Collection"
want "1 no" "$? $([ -f "$T/cmd" ] && echo yes || echo no)" "another core by the screen's end: nothing more"

fresh
printf '%s|collection|1|p_Crazy Taxi\n' $(( $(date +%s) - 120 )) > "$FAILED"
failed_show "Pinedra Collection"
want "0 no no" "$? $([ -f "$T/called" ] && echo yes || echo no) $([ -f "$FAILED" ] && echo yes || echo no)" "a note two minutes old: no screen, and it is gone"

fresh
echo "nothing of a note" > "$FAILED"
failed_show "Pinedra Collection"
want "0 no" "$? $([ -f "$T/called" ] && echo yes || echo no)" "a file that is no note: no screen"

fresh
printf '%s|collection|x; reboot|p_Crazy Taxi\n' "$(date +%s)" > "$FAILED"
failed_show "Pinedra Collection"
want "0 no" "$? $([ -f "$T/called" ] && echo yes || echo no)" "a status that is no number: no screen"

exit $fail

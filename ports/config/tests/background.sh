#!/bin/bash
# background.sh - which games put the other programs at the lowest priority (ports/launcher/pinedrad.sh:
# background_hold, taken out of the daemon's file). Status 0 when every case ends as expected.
set -u
D=$(cd "$(dirname "$0")/../../launcher" && pwd)
RBFNAME_FILE=$(mktemp "${TMPDIR:-/tmp}/background.XXXXXX")
trap 'rm -f "$RBFNAME_FILE"' EXIT
eval "$(sed -n '/^background_hold() {/,/^}$/p' "$D/pinedrad.sh")"
declare -F background_hold > /dev/null || { echo "background_hold: not found in pinedrad.sh"; exit 1; }
others_hold() { did=held; }
others_idle() { did="$did $1"; }
fail=0
is() {                                  # is CORE WANT
    printf %s "$1" > "$RBFNAME_FILE"; did=; background_hold
    if [ "$did" = "$2" ]; then echo "ok      $1: $did"; else echo "FAILED  $1: '$did', expected '$2'"; fail=1; fi
}
is "Pinedra Collection" "held hold"
is "Pinedra ES2" "held hold"
is KonamiHornet "held go"
exit $fail

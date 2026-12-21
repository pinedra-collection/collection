#!/bin/bash
# tag_off.sh - the daemon's tag_off (ports/launcher/pinedrad.sh): the tag of the core before taken off the
# control block when MiSTer's menu comes, and only then. The function is taken out of the daemon's file and run
# with a devmem that keeps a table, a core name, a time of the name's write and a clock made up here. Status 0
# when every case leaves the word as expected.
set -u
D=$(cd "$(dirname "$0")/../../launcher" && pwd)
eval "$(grep '^TAG_FRESH=' "$D/pinedrad.sh")"
eval "$(sed -n '/^tag_off() {$/,/^}$/p' "$D/pinedrad.sh")"
declare -F tag_off > /dev/null || { echo "tag_off: not found in pinedrad.sh"; exit 1; }
[[ ${TAG_FRESH:-} =~ ^[0-9]+$ ]] || { echo "TAG_FRESH: not found in pinedrad.sh"; exit 1; }

TAG=$(( 0x31000010 ))
declare -A MEM
reads=0 writes=0 other=0 LOG=
devmem() {      # devmem ADDRESS 32 [VALUE], as the MiSTer's: prints the word, or writes it
    local a=$(( $1 ))
    [ "$a" = "$TAG" ] || other=$(( other + 1 ))
    if [ $# -ge 3 ]; then
        [ -n "${MEM[$a]+x}" ] || return 1
        MEM[$a]=$(( $3 )); writes=$(( writes + 1 ))
        return 0
    fi
    reads=$(( reads + 1 ))
    [ -n "${MEM[$a]+x}" ] || return 1
    printf '0x%08X\n' "${MEM[$a]}"
}
NAME=MENU WRITTEN=1000.000 SEP=.
corename() { echo "$NAME"; }
stat() { [ -n "$WRITTEN" ] || return 1; echo "${WRITTEN/./$SEP}"; }     # (stat -c %.3Y /tmp/CORENAME)
log() { LOG=$*; }
unset EPOCHREALTIME             # (bash's own clock: a plain variable once it was unset)

PVR2=0x32525650
PNDR=0x52444E50
fail=0
# try TEXT NAME TAG AGE_MS EXPECTED_TAG [EXPECTED_WRITES]: the name written AGE_MS ago ("-": its time cannot be read)
try() {
    local text=$1 want=$5 wr=${6:-} got ms
    NAME=$2 MEM=() reads=0 writes=0 other=0 LOG=
    [ "$3" = none ] || MEM[$TAG]=$(( $3 ))
    if [ "$4" = - ]; then
        WRITTEN=
        EPOCHREALTIME=1000${SEP}000000
    else
        WRITTEN=1000.000
        ms=$(( 1000000 + $4 ))
        EPOCHREALTIME=$(( ms / 1000 ))${SEP}$(printf '%03d' $(( ms % 1000 )))417
    fi
    tag_off
    if [ "$3" = none ]; then got=none; else got=$(printf '0x%08X' "${MEM[$TAG]}"); fi
    [ "$want" = none ] || want=$(printf '0x%08X' $(( want )))
    if [ "$got" != "$want" ]; then
        echo "FAIL  $text: the word is $got, expected $want"; fail=1
    elif [ -n "$wr" ] && [ "$writes" != "$wr" ]; then
        echo "FAIL  $text: $writes writes, expected $wr"; fail=1
    elif [ "$other" != 0 ]; then
        echo "FAIL  $text: $other reads or writes of another word"; fail=1
    else
        echo "ok    $text${LOG:+ ($LOG)}"
    fi
}

try "the menu, the SPEC VR2 core's tag, the name 40 ms old"  MENU $PVR2 40 0 1
try "the menu, the GL core's tag"                            MENU $PNDR 40 0 1
try "the menu, the name written this millisecond"            MENU $PVR2 0 0 1
try "the menu, one millisecond inside the limit"             MENU $PVR2 $(( TAG_FRESH - 1 )) 0 1
try "the menu, at the limit: the word stays"                 MENU $PVR2 $TAG_FRESH $PVR2 0
try "the menu, the name a second old (a load may be there)"  MENU $PVR2 1100 $PVR2 0
try "the menu, the name minutes old (the daemon's start)"    MENU $PVR2 600000 $PVR2 0
try "the menu, the clock behind the name's time"             MENU $PVR2 -50 $PVR2 0
try "the menu, the name's time not to be read"               MENU $PVR2 - $PVR2 0
try "the menu, the word 0 already: nothing written"          MENU 0 40 0 0
try "the menu, no control block to read"                     MENU none 40 none 0
try "a game of Pinedra's, just loaded: its tag stays"        "p_Crazy Taxi" $PVR2 40 $PVR2 0
try "Pinedra Collection, just loaded"                        "Pinedra Collection" $PNDR 40 $PNDR 0
[ "$reads" = 0 ] || { echo "FAIL  Pinedra Collection: the word was read ($reads)"; fail=1; }
try "another system's core: its memory is not looked at"     SNES $PVR2 40 $PVR2 0
[ "$reads" = 0 ] || { echo "FAIL  another system's core: the word was read ($reads)"; fail=1; }
try "no core name"                                           "" $PVR2 40 $PVR2 0
SEP=,
try "a decimal comma in both times"                          MENU $PVR2 40 0 1
try "a decimal comma, past the limit"                        MENU $PVR2 900 $PVR2 0
SEP=.

# the main loop looks at the tag before it waits for the shortcuts, which can take seconds
a=$(grep -n '^    tag_off' "$D/pinedrad.sh" | head -1 | cut -d: -f1)
b=$(grep -n '^    sync_wait$' "$D/pinedrad.sh" | head -1 | cut -d: -f1)
if [ -n "$a" ] && [ -n "$b" ] && [ "$a" -lt "$b" ] && [ $(( b - a )) -le 2 ]; then
    echo "ok    the loop: tag_off right before sync_wait"
else
    echo "FAIL  the loop: tag_off (line ${a:-none}) is not right before sync_wait (line ${b:-none})"; fail=1
fi
exit $fail

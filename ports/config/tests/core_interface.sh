#!/bin/bash
# core_interface.sh - the daemon's core_interface (ports/launcher/pinedrad.sh) against control blocks
# made up here: the function is taken out of the daemon's file and run with a devmem that answers from
# a table. Status 0 when every case gives the level expected.
set -u
D=$(cd "$(dirname "$0")/../../launcher" && pwd)
eval "$(sed -n '/^core_interface() {$/,/^}$/p' "$D/pinedrad.sh")"
declare -F core_interface > /dev/null || { echo "core_interface: not found in pinedrad.sh"; exit 1; }

declare -A MEM
devmem() {      # devmem ADDRESS 32: the word, as the MiSTer's prints it; status 1 where there is none
    local a=$(( $1 ))
    [ -n "${MEM[$a]+x}" ] || return 1
    printf '0x%08X\n' "${MEM[$a]}"
}
block() {       # block TAG LEVEL [WORD_LOW WORD_HIGH]: a control block with these words
    MEM=()
    MEM[$(( 0x31000010 ))]=$(( $1 ))
    MEM[$(( 0x31000014 ))]=$(( $2 ))
    if [ $# -ge 4 ]; then
        MEM[$(( 0x310000C0 ))]=$(( $3 ))
        MEM[$(( 0x310000C4 ))]=$(( $4 ))
    fi
}
PNDR=0x52444E50
PES2=0x32534550
NEW=0x54534554      # "TEST": a tag the daemon has no row for
fail=0
want() {        # want LEVEL TEXT
    local got
    got=$(core_interface)
    if [ "$got" = "$1" ]; then echo "ok    $2: $got"; else echo "FAIL  $2: $got, expected $1"; fail=1; fi
}

block $PNDR 21;                     want 21 "the GL core, no word"
block $PNDR 16;                     want 16 "an older GL core"
block $PES2 1;                      want 21 "the ES2 profile's core at level 1"
block $PES2 4;                      want 21 "the ES2 profile's core at level 4"
block $PES2 9;                      want 21 "a later ES2 core without the word"
block $NEW 1;                       want 0  "an unknown tag, no word"
block $NEW 30;                      want 0  "an unknown tag with a high level, no word"
block 0 0;                          want 0  "memory never written"
block 0 0 0 0;                      want 0  "memory all zero"
block $PNDR 22 $(( 22 << 16 | 22 )) $PNDR;  want 22 "the GL core with its word"
block $PES2 5 $(( 5 << 16 | 22 )) $PES2;    want 22 "an ES2 core with its word"
block $NEW 1 $(( 1 << 16 | 23 )) $NEW;      want 23 "an unknown tag with its word"
block $NEW 1 $(( 1 << 16 | 3 )) $NEW;       want 3  "an unknown tag with a low interface level"
block $PES2 4 $(( 5 << 16 | 22 )) $PES2;    want 21 "the word of a later level of the same variant left in memory"
block $PES2 4 $(( 4 << 16 | 22 )) $PNDR;    want 21 "the word of another variant left in memory"
block $PNDR 21 $(( 22 << 16 | 22 )) $PNDR;  want 21 "a newer GL core's word under an older GL core"
block $NEW 1 $(( 2 << 16 | 23 )) $NEW;      want 0  "an unknown tag, the word of another level"
block $PNDR 21 0xFFFFFFFF 0xFFFFFFFF;       want 21 "the word's place full of ones"
block $PNDR 0x00150015 $(( 0x15 << 16 | 30 )) $PNDR; want $(( 0x00150015 )) "a level beyond 16 bits never matches the word"
MEM=();                             want 0  "no control block to read"
MEM=([$(( 0x31000010 ))]=$(( PNDR )));     want 0  "the tag alone"

# the daemon's use: Quit to Pinedra Collection from interface level 17
eval "$(sed -n '/^quit_arm() {$/,/^}$/p' "$D/pinedrad.sh")"
arm() {         # arm TEXT EXPECTED: quit_bit after quit_arm for a game
    quit_bit=x
    MEM[$(( 0x3100201C ))]=$(( 0x80000000 ))
    quit_arm "Some Game"
    if [ "$quit_bit" = "$2" ]; then echo "ok    quit_arm, $1: '${quit_bit}'"; else echo "FAIL  quit_arm, $1: '${quit_bit}', expected '$2'"; fail=1; fi
}
block $PNDR 21;     arm "the GL core at 21" 1
block $PNDR 16;     arm "the GL core at 16" ""
block $PES2 4;      arm "the ES2 profile's core at level 4" 1
block $NEW 40;      arm "an unknown tag at level 40" ""
block $NEW 1 $(( 1 << 16 | 21 )) $NEW;  arm "an unknown tag whose word says 21" 1
block $PNDR 21;     quit_bit=x; quit_arm "Pinedra Collection"
[ -z "$quit_bit" ] && echo "ok    quit_arm, Pinedra Collection itself: ''" || { echo "FAIL  quit_arm, Pinedra Collection itself: '$quit_bit'"; fail=1; }
exit $fail

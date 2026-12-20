#!/bin/bash
# position.sh - the daemon's position (ports/launcher/pinedrad.sh) against control blocks made up here: the
# function is taken out of the daemon's file and run with a devmem that answers from a table and keeps what is
# written. The analog word at 0x48: the picture's position and the flicker filter for every core, and the
# picture's width (bits 24:20, from settings/all.cfg's vr2_width) for the Pinedra SPEC VR2 core alone.
# Status 0 when every case writes the word expected.
set -u
D=$(cd "$(dirname "$0")/../../launcher" && pwd)
eval "$(sed -n '/^position() {$/,/^}$/p' "$D/pinedrad.sh")"
declare -F position > /dev/null || { echo "position: not found in pinedrad.sh"; exit 1; }
PND=$(mktemp -d)
trap 'rm -rf "$PND"' EXIT
mkdir -p "$PND/settings"

declare -A MEM
devmem() {      # devmem ADDRESS 32 [VALUE]: the word read, as the MiSTer's prints it, or written
    local a=$(( $1 ))
    if [ $# -ge 3 ]; then
        [ -n "${MEM[$(( 0x31000010 ))]+x}" ] || return 1     # no control block: nothing to write to
        MEM[$a]=$(( $3 ))
        return 0
    fi
    [ -n "${MEM[$a]+x}" ] || return 1
    printf '0x%08X\n' "${MEM[$a]}"
}
PNDR=0x52444E50
PES2=0x32534550
PVR2=0x32525650
APOS=0x534F5041
fail=0
cfg() { printf '%s\n' "$@" > "$PND/settings/all.cfg"; }
want() {        # want TAG WORD TEXT: position on a core with this tag writes this word, with the word's own tag
    MEM=([$(( 0x31000010 ))]=$(( $1 )) [$(( 0x31000048 ))]=$(( 0xFFFFFFFF )) [$(( 0x3100004C ))]=0)
    position
    local got=${MEM[$(( 0x31000048 ))]} tag=${MEM[$(( 0x3100004C ))]}
    if [ "$got" = "$(( $2 ))" ] && [ "$tag" = "$(( APOS ))" ]; then printf 'ok    %s: 0x%08X\n' "$3" "$got"
    else printf 'FAIL  %s: 0x%08X tag 0x%08X, expected 0x%08X\n' "$3" "$got" "$tag" "$(( $2 ))"; fail=1; fi
}

rm -f "$PND/settings/all.cfg"
want $PNDR 0 "no settings file, the GL core"
want $PVR2 0 "no settings file, the SPEC VR2 core"
cfg crt_hpos=6 crt_vpos=-3 crt_mix=2
want $PNDR $(( 2 << 16 | (-3 & 31) << 8 | 3 )) "position and filter, the GL core"
want $PVR2 $(( 2 << 16 | (-3 & 31) << 8 | 3 )) "position and filter, the SPEC VR2 core without a width"
cfg crt_hpos=6 crt_vpos=-3 crt_mix=2 vr2_width=90
want $PVR2 $(( 10 << 20 | 2 << 16 | (-3 & 31) << 8 | 3 )) "width 90 with position and filter, the SPEC VR2 core"
want $PNDR $(( 2 << 16 | (-3 & 31) << 8 | 3 )) "width 90, the GL core: not given the bits"
want $PES2 $(( 2 << 16 | (-3 & 31) << 8 | 3 )) "width 90, the ES2 profile's core: not given the bits"
want 0 $(( 2 << 16 | (-3 & 31) << 8 | 3 )) "width 90, a control block without a tag"
cfg vr2_width=100;      want $PVR2 0 "width 100: the full width"
cfg vr2_width=99;       want $PVR2 $(( 1 << 20 )) "width 99"
cfg vr2_width=80;       want $PVR2 $(( 20 << 20 )) "width 80, the narrowest"
cfg vr2_width=79;       want $PVR2 0 "width 79: out of range, the full width"
cfg vr2_width=101;      want $PVR2 0 "width 101: out of range"
cfg vr2_width=090;      want $PVR2 0 "width 090: not a value Collection writes"
cfg vr2_width=;         want $PVR2 0 "an empty width"
cfg vr2_width=wide;     want $PVR2 0 "a word for a width"
cfg vr2_width=85 vr2_width=95
want $PVR2 $(( 5 << 20 )) "two lines: the last one"
cfg crt_hpos=-32 crt_vpos=15 vr2_width=88
want $PVR2 $(( 12 << 20 | 15 << 8 | (-16 & 31) )) "width 88 with the position at its ends"

# no control block at all (another core's memory, or none): nothing written, status 0
MEM=()
cfg vr2_width=90
position; s=$?
if [ $s = 0 ] && [ ${#MEM[@]} = 0 ]; then echo "ok    no control block: nothing written"
else echo "FAIL  no control block: status $s, ${#MEM[@]} words written"; fail=1; fi
exit $fail

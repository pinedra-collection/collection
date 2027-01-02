#!/bin/bash
# entry_mra.sh - which file the daemon loads for a game Pinedra Collection launches (ports/launcher/pinedrad.sh:
# entry_mra and entry_core, taken out of the daemon's file): the entry of the arcade kind of a title with its own button names,
# and only while the copy of the core it names is there. Status 0 when every case ends as expected.
set -u
D=$(cd "$(dirname "$0")/../../launcher" && pwd)
T=$(mktemp -d "${TMPDIR:-/tmp}/entry_mra.XXXXXX")
trap 'rm -rf "$T"' EXIT
eval "$(sed -n '/^entry_mra() {$/,/^}$/p; /^entry_core() {$/,/^}$/p' "$D/pinedrad.sh")"
declare -F entry_mra entry_core > /dev/null || { echo "entry_mra, entry_core: not found in pinedrad.sh"; exit 1; }
M="$T/_Pinedra Collection"
mkdir -p "$M/cores"
fail=0
is() {                                  # is EXPECTED TEXT: what entry_mra prints for the game "Cave Story"
    local got
    got=$(entry_mra "$M" "Cave Story") || got=
    if [ "$got" = "$1" ]; then echo "ok      $2"; else echo "FAILED  $2: '$got', expected '$1'"; fail=1; fi
}
is "" "no entry: the shortcut"
printf '<misterromdescription>\n  <setname>p_Cave Story</setname>\n  <rbf>Pinedra Collection 125 MHz</rbf>\n</misterromdescription>\n' > "$M/Cave Story.mra"
is "" "an entry without its core's copy: the shortcut"
: > "$M/cores/Pinedra Collection.rbf"
is "" "another core's copy does not count"
: > "$M/cores/Pinedra Collection 125 MHz.rbf"
is "$M/Cave Story.mra" "the entry with its core's copy"
printf 'no core named\n' > "$M/Cave Story.mra"
is "" "an entry that names no core: the shortcut"
# a core's name that is not the title's: the entry by its <setname>
by() {                                  # by EXPECTED CORE TEXT
    local got
    got=$(entry_core "$M" "$2") || got=
    if [ "$got" = "$1" ]; then echo "ok      $3"; else echo "FAILED  $3: '$got', expected '$1'"; fail=1; fi
}
printf '<misterromdescription>\n  <setname>p_Short</setname>\n  <rbf>Pinedra HyperNG64</rbf>\n</misterromdescription>\n' > "$M/A Long - Title.mra"
by "" "p_Short" "by the core's name, without the core's copy: none"
: > "$M/cores/Pinedra HyperNG64.rbf"
by "$M/A Long - Title.mra" "p_Short" "by the core's name"
by "" "p_Shor" "a part of a core's name is none"
by "" "" "no name: none"
exit $fail

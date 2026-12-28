#!/bin/bash
# right_core.sh - the daemon's right_core (ports/launcher/pinedrad.sh): a game that an update moved to a core of its
# own, started by a shortcut that still names the shared core. The functions are taken out of the daemon's file and
# run on a folder made up here. Status 0 when every case is as expected.
set -u
D=$(cd "$(dirname "$0")/../../launcher" && pwd)
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
for f in own_core own_core_now right_core; do
    eval "$(sed -n "/^$f() {\$/,/^}\$/p" "$D/pinedrad.sh" | sed "s#/tmp/#$T/#g")"
    declare -F $f > /dev/null || { echo "$f: not found in pinedrad.sh"; exit 1; }
done
FAT=$T/fat PND=$T/fat/pinedra TABLE=$T/cores.txt CMD=
mkdir -p "$PND/settings" "$PND/es2core"
printf 'p_Quake|quake|run\np_Abuse|abuse|run|pinedra/es2core/Pinedra ES2\n' > "$TABLE"
log() { :; }
mister_cmd() { CMD=$*; }
date() { echo "$NOW"; }
NOW=1000 fail=0 right_core_t=0 right_core_n=
# try TEXT NAME LOADED_CORE EXPECTED_CORE ("-": nothing loaded)
try() {
    local got=-
    CMD=; rm -f "$T/pinedra_load.mgl"; printf '%s' "$3" > "$T/RBFNAME"
    if right_core "$2"; then
        [ "$CMD" = "load_core $T/pinedra_load.mgl" ] && got=$(sed -n 's/.*<rbf>\(.*\)<.rbf>.*/\1/p' "$T/pinedra_load.mgl")
        grep -q "<setname>$2</setname>" "$T/pinedra_load.mgl" || got="no setname"
    elif [ -n "$CMD" ]; then got="status 1, but $CMD"; fi
    if [ "$got" = "$4" ]; then echo "ok    $1"; else echo "FAIL  $1: $got, expected $4"; fail=1; fi
}
E2="pinedra/es2core/Pinedra ES2"
try "the core's file is not there" p_Abuse "Pinedra Collection" -
: > "$FAT/$E2.rbf"
try "an old shortcut at 125 MHz" p_Abuse "Pinedra Collection 125 MHz" "$E2"
try "the same name again at once: not a second time" p_Abuse "Pinedra Collection 125 MHz" -
NOW=1030
try "an old shortcut at 100 MHz, later" p_Abuse "Pinedra Collection" "$E2"
NOW=1060
try "the right core" p_Abuse "Pinedra ES2" -
try "a game on the shared core" p_Quake "Pinedra Collection 125 MHz" -
try "another system's core of that name" p_Abuse SNES -
: > "$FAT/$E2 100 MHz.rbf"; echo gpu_mhz=100 > "$PND/settings/all.cfg"
try "GPU clock at 100 MHz" p_Abuse "Pinedra Collection" "$E2 100 MHz"
NOW=1090; try "that core loaded" p_Abuse "Pinedra ES2 100 MHz" -
echo 1085 > "$T/pinedra_from_collection"
try "from Pinedra Collection" p_Abuse "Pinedra Collection" "$E2 100 MHz"
[ "$(cat "$T/pinedra_from_collection")" = 1090 ] || { echo "FAIL  Pinedra Collection's Launch: its time"; fail=1; }
echo 900 > "$T/pinedra_from_collection"; NOW=1130
try "not from Pinedra Collection" p_Abuse "Pinedra Collection" "$E2 100 MHz"
[ "$(cat "$T/pinedra_from_collection")" = 900 ] || { echo "FAIL  an old Launch's time was changed"; fail=1; }
exit $fail

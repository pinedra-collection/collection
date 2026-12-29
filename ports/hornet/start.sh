#!/bin/sh
# start.sh SET - Started by the run.sh of a Hornet game, in that game's folder, once its core is loaded: SET is the
# game by MAME's name. Status 75: another core was loaded. Any other that is not 0: the log's last line says why.
H=$(cd "$(dirname "$0")" && pwd)
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-${PWD##*/}}"
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 1
[ -x "$H/gradius4" ] || { echo "start.sh: the program is not installed ($H/gradius4)"; exit 1; }
out=$(sh "$H/prepare.sh" "$1") || { echo "$out" | tail -n 1; exit 1; }

# The processor's clock while the game runs, the player's choice in Pinedra Collection, as virtuatennis2/run.sh does
pnd_clock() {
    python3 - "$1" 2> /dev/null << 'EOF'
import ctypes, sys
try:
    gl = ctypes.CDLL("/media/fat/pinedra/lib/libGL.so.1")
    was = gl.pnd_gl_cpu_mhz()
    want = int(sys.argv[1]) if sys.argv[1].isdigit() else 0
    if want in (800, 1000, 1200) and want != was:
        gl.pnd_gl_cpu_set(want)
    print(was)
except Exception:
    pass
EOF
}
all=/media/fat/pinedra/settings/all.cfg
grep -q '^overlay=[12]' $all 2> /dev/null && export PND_HUD="${PND_HUD-1}"

# The game's thread has CPU 0 to itself, in a cpuset partition. Linux, MiSTer and the sound share CPU 1
G=/tmp/g4cg game= was= stopped=
before() {
    for p in $(pidof gradius4 2> /dev/null); do
        case "$(readlink "/proc/$p/exe")" in */gradius4 | *"/gradius4 (deleted)") echo "$p" ;; esac
    done
}
ungroup() {
    [ -d $G/game ] || return 0
    rmdir $G/game
    echo -cpuset > $G/cgroup.subtree_control
    umount $G
    rmdir $G
}
back() {
    ungroup 2> /dev/null
    [ -z "$was" ] || pnd_clock "$was" > /dev/null
    was=
}
# a game from before has lost its core and leaves by itself
i=0; while [ -n "$(before)" ] && [ $i -lt 25 ]; do sleep 0.2; i=$((i + 1)); done
[ -z "$(before)" ] || { kill $(before); sleep 1; }
i=0; while [ -d $G/game ] && [ $i -lt 15 ]; do sleep 0.2; i=$((i + 1)); done
ungroup 2> /dev/null
trap back EXIT
trap 'stopped=1; [ -z "$game" ] || kill "$game" 2> /dev/null' INT TERM HUP
was=$(pnd_clock "${PND_CPU_FORCE-$(sed -n 's/^cpu_mhz=\([0-9]*\).*/\1/p' $all 2> /dev/null | tail -n 1)}")
mkdir -p $G && mount -t cgroup2 none $G && echo +cpuset > $G/cgroup.subtree_control && mkdir $G/game &&
    echo threaded > $G/game/cgroup.type
echo 0 > $G/game/cpuset.cpus
echo 0 > $G/game/cpuset.cpus.exclusive
echo isolated > $G/game/cpuset.cpus.partition

core=$(cat /tmp/CORENAME 2> /dev/null)
[ -z "$stopped" ] || exit 0
"$H/gradius4" "$1" "$D" -g $G/game &
game=$!
wait $game; s=$?
while kill -0 $game 2> /dev/null; do wait $game; s=$?; done
# 0 without a signal is the OSD's Quit. The daemon loads Pinedra Collection for it within about a second: waited
# for here, so that it does not load a second core over it
i=0
while [ $s = 0 ] && [ -z "$stopped" ] && [ $i -lt 25 ]; do
    [ "$(cat /tmp/CORENAME 2> /dev/null)" = "$core" ] || s=75
    sleep 0.2
    i=$((i + 1))
done
exit $s

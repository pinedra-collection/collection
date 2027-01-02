#!/bin/sh
# Virtual-On Oratorio Tangram on the Pinedra SPEC VR2 core, the arcade game (NAOMI) or the Dreamcast game: the daemon starts
# this when that core is loaded as "p_Virtual-On Oratorio Tangram" (pinedra/cores.txt). The programs hold no game code: they
# translate the player's own copy for the ARM while it runs; the core draws for them.
#
# The data folder (settings.sh's pnd_data, /media/fat/games/pinedra/virtualon unless Pinedra Collection moved it):
#   arcade/   the player's vonot.zip and naomi.zip, what prepare.sh makes from them, the game's settings and save states
#   dc/       the player's own disc image in disc/ (US release, a .gdi with its tracks); memory card and save states in vmu/
# Which version: Pinedra Collection's Version row (version= in settings/virtualon.cfg; PND_VO_VERSION for a test), else the
# arcade game; the other one where the chosen one's files are not there
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-virtualon}"
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || { echo "run.sh: the game's folder can't be reached: is its drive connected? ($D)"; exit 1; }
V=${PND_VO_VERSION-$(sed -n 's/^version=\([a-z]*\).*/\1/p' /media/fat/pinedra/settings/virtualon.cfg 2> /dev/null | tail -n 1)}
has_arcade= has_dc=
[ -f "$D/arcade/vonot.zip" ] && has_arcade=1
ls "$D"/dc/disc/*.[gG][dD][iI] > /dev/null 2>&1 && has_dc=1
case $V in dc) [ "$has_dc" ] || V=arcade ;; *) V=arcade; [ "$has_arcade" ] || V=dc ;; esac
[ "$has_arcade$has_dc" ] || { echo "run.sh: no version's files in $D"; exit 1; }
[ -x "$PKG/$V/von.mister" ] || { echo "run.sh: the program is not installed ($PKG/$V/von.mister)"; exit 1; }
sh "$PKG/prepare.sh" "$V" || exit 1         # (done at the install; here for a folder filled by hand)
# The processor's clock while the game runs: the player's choice in Pinedra Collection (settings/all.cfg's cpu_mhz=; this
# game's own line wins, settings.sh's PND_CPU_FORCE), put back when the game ends. The speed was measured at 1000 MHz
pnd_clock() {
    python3 - "$1" 2> /dev/null << 'PY'
import ctypes, sys
try:
    lib = ctypes.CDLL("/media/fat/pinedra/lib/libGL.so.1")
    was = lib.pnd_gl_cpu_mhz()
    want = int(sys.argv[1] or 0) if sys.argv[1].isdigit() else 0
    if want in (800, 1000, 1200) and want != was:
        lib.pnd_gl_cpu_set(want)
    print(was)
except Exception:
    pass
PY
}
want=${PND_CPU_FORCE-$(sed -n 's/^cpu_mhz=\([0-9]*\).*/\1/p' /media/fat/pinedra/settings/all.cfg 2> /dev/null | tail -n 1)}
was=$(pnd_clock "$want")
back() { [ -z "$was" ] || pnd_clock "$was" > /dev/null; was=; }
trap 'back; exit 143' TERM HUP INT
# The core's start animation, which this program has none of; not with Start animation off (ports/vr2core/splash.c).
# 3 and 75: another core was loaded meanwhile
if [ -x "$PKG/../vr2core/splash" ]; then
    "$PKG/../vr2core/splash"
    case $? in 3 | 75) back; exit 75 ;; esac
fi
# whole frames: fields, the core's way on an interlaced analog output, flicker while a game is below 60
export PND_VR2=1 PND_VR2_FIELD=${PND_VR2_FIELD-0} PND_WAIT_NAP=100 PND_GAME_RT=4 PND_SLOW=1 PND_FFST_SPIN=40 PND_SWAP_CORES=1 \
    PND_HOLD=0 PND_TICK_US=4000 PND_TICK_IDLE_US=8000
if [ "$V" = dc ]; then mkdir -p "$D/dc/vmu"; cd "$D/dc" || { back; exit 1; }; set -- --data disc --vmu vmu; L=/tmp/dcvo_load
else cd "$D/arcade" || { back; exit 1; }; set -- --data .; L=/tmp/von_load; fi
while :; do
    "$PKG/$V/von.mister" "$@" --headless
    s=$?
    case $s in
    9) unset STATE_LOAD STATE_REFUSED ;;                                            # "Reset" in the OSD
    10) unset STATE_REFUSED; STATE_LOAD=$(cat $L); export STATE_LOAD ;;              # "Restore state"
    2) [ "$STATE_LOAD" ] || break; unset STATE_LOAD; export STATE_REFUSED=1 ;;       # the state could not be loaded: from the beginning
    *) break ;;
    esac
done
back
[ "$s" = 3 ] && s=75                # the program's "my core is gone" is the daemon's 75: not a fault
exit "$s"

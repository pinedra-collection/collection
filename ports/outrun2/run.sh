#!/bin/sh
# OutRun 2 on the Pinedra SPEC VR2 core: the daemon starts this when that core is loaded as "p_OutRun 2"
# (pinedra/cores.txt). The program is ArkRetro's engine for the Dreamcast, built to run on the ARM; the core draws for
# it. Nothing of the game is in Pinedra's package: the program comes from its own repository when the game is
# installed (source.txt), into port/ here.
#
# The data folder (settings.sh's pnd_data, /media/fat/games/pinedra/outrun2 unless Pinedra Collection moved it):
#   disc/      the player's disc image, as ArkRetro's converter wrote it, and prepared beside it (prepare.py's note)
#   ps2/       optional: the PS2 disc's image
#   *.DAT      what prepare.sh made from the PS2 disc's image
#   saves/     the memory card
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-outrun2}"
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 1
[ -x "$PKG/port/outrun2" ] || { echo "run.sh: the game's program is not installed ($PKG/port/outrun2)"; exit 1; }
# The Multilingual version reads what the PS2 disc brings (the .DAT files and the image
# in ps2/) from the folder it is started in, where they are there. The Dreamcast version, Pinedra Collection's Version
# row (version=dreamcast in settings/outrun2.cfg; PND_OR_VERSION for tests), starts where none of them is
ver=${PND_OR_VERSION-$(sed -n 's/^version=\([a-z]*\).*/\1/p' /media/fat/pinedra/settings/outrun2.cfg 2> /dev/null | tail -n 1)}
# The disc image checked, where it is not yet: Pinedra Collection does this right after its install (prepare.sh). Where an
# install was cut short, the rest from the PS2 disc's image is made here: three minutes, with the core's screen black.
# Where that can't be done (no room on the card), the converted disc is enough for the Dreamcast version
check=check
[ "$ver" = dreamcast ] || for f in "$D"/ps2/*.[iI][sS][oO]; do [ -f "$f" ] && [ ! -f "$D/ps2/made" ] && check=; done
out=$(sh "$PKG/prepare.sh" $check) || {
    echo "$out" | tail -n 1
    [ -z "$check" ] && [ -f "$D/prepared" ] || exit 1
    echo "run.sh: the PS2 disc's files could not be made, so the Dreamcast version starts"
    ver=dreamcast
}
disc=$(sed -n 's/^disc=//p' "$D/prepared" 2> /dev/null)
[ "$disc" ] || { echo "run.sh: no disc image in $D/disc"; exit 1; }
case $disc in /*) ;; *) disc=$D/$disc ;; esac
[ -f "$disc" ] || { echo "run.sh: the disc image is gone ($disc)"; exit 1; }
mkdir -p "$D/saves"
# The processor's clock while the game runs: the player's choice in Pinedra Collection (settings/all.cfg's cpu_mhz=;
# this game's own line wins, settings.sh's PND_CPU_FORCE), set through Pinedra's library and put back when the game
# ends, as crazytaxi/run.sh does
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
# The core's start animation, which this program has none of: once after the core was loaded, not with Start animation
# off in Pinedra Collection (ports/vr2core/splash.c). 3 and 75: another core was loaded meanwhile
if [ -x "$PKG/../vr2core/splash" ]; then
    "$PKG/../vr2core/splash"
    case $? in 3 | 75) back; exit 75 ;; esac
fi
# Whole 640 x 480 frames, as Crazy Taxi: with the analog output interlaced the core's driver would draw a field a frame
export PND_VR2_FIELD=${PND_VR2_FIELD-0}
[ "$ver" = dreamcast ] && cd "$D/disc" || cd "$D" || exit 1
PND_SAVES="$D/saves" "$PKG/port/outrun2" "$disc"
s=$?
back
# 75: another core was loaded, the daemon's own code for that. 6 (the core stopped answering) and any other are faults,
# with the log's last line saying so
exit "$s"

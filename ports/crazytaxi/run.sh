#!/bin/sh
# Crazy Taxi on the Pinedra SPEC VR2 core, the arcade game (NAOMI) or the Dreamcast game: the daemon starts this when
# that core is loaded as "p_Crazy Taxi" (pinedra/cores.txt). Each program is the game itself, built to run on the
# ARM; the core draws for it. Nothing of the game is in Pinedra's package: the two programs come from their own
# repositories when the game is installed (source.txt), into arcade/ and dc/ here.
#
# The data folder (settings.sh's pnd_data, /media/fat/games/pinedra/crazytaxi unless Pinedra Collection moved it)
# has a folder a version:
#   arcade/   the player's own ROM files, crzytaxi.zip and naomi.zip as MAME names them, and what the arcade
#             program's prepare.py makes from them at the first start: the ROM board's image, the BIOS ROM and the
#             machine as the BIOS hands it to the game. The game's settings and scores too (eeprom.bin, sram.bin)
#   dc/       the player's own disc image in disc/ (the European release, a .gdi or a .cue with its tracks) and the
#             disc's files, which the Dreamcast program's prepare.py takes out of it at the first start. The memory
#             card is the folder vmu/ there
# Which version starts: Pinedra Collection's Version row (version=arcade or version=dc in settings/crazytaxi.cfg;
# PND_CT_VERSION names one for a test), else the arcade game; the other one where the chosen one's files are not
# there.
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-crazytaxi}"
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 1
# A version's first start takes up to a minute before the game appears, while its files are made. A core just
# loaded shows its first framebuffer until its program's first frame (the daemon puts Pinedra's logo there): the
# same picture with a line that says what is going on, while prepare.py runs (preparing.bgra.gz: 640 x 480 words)
preparing() {
    python3 -c 'import gzip, mmap, os, sys
p = gzip.decompress(open(sys.argv[1], "rb").read())
m = mmap.mmap(os.open("/dev/mem", os.O_RDWR | os.O_SYNC), len(p), offset=0x30000000)
m.write(p)' "$PKG/preparing.bgra.gz" 2> /dev/null
}
V=${PND_CT_VERSION-$(sed -n 's/^version=\([a-z]*\).*/\1/p' /media/fat/pinedra/settings/crazytaxi.cfg 2> /dev/null | tail -n 1)}
has_arcade= has_dc=
[ -f "$D/arcade/crzytaxi.zip" ] && has_arcade=1
{ [ -f "$D/dc/1ST_READ.BIN" ] || [ -d "$D/dc/disc" ]; } && has_dc=1
case $V in dc) [ "$has_dc" ] || V=arcade ;; *) V=arcade; [ "$has_arcade" ] || V=dc ;; esac
if [ "$V" = dc ]; then
    [ "$has_dc" ] || { echo "run.sh: no version's files in $D"; exit 1; }
    [ -x "$PKG/dc/crazytaxi-dc" ] || { echo "run.sh: the Dreamcast game's program is not installed ($PKG/dc/crazytaxi-dc)"; exit 1; }
    if [ ! -f "$D/dc/prepared" ]; then
        echo "run.sh: the disc's files are taken out of the image in $D/dc/disc (about a minute)"
        preparing
        python3 "$PKG/dc/prepare.py" "$D/dc/disc" "$D/dc" || exit 1
    fi
    mkdir -p "$D/dc/vmu"
else
    [ -x "$PKG/arcade/crzytaxi" ] || { echo "run.sh: the arcade game's program is not installed ($PKG/arcade/crzytaxi)"; exit 1; }
    if [ ! -f "$D/arcade/prepared" ]; then
        echo "run.sh: the game's files are made from the ROM files in $D/arcade (about half a minute)"
        preparing
        python3 "$PKG/arcade/prepare.py" "$D/arcade/crzytaxi.zip" "$D/arcade/naomi.zip" "$D/arcade" || exit 1
    fi
fi
# The processor's clock while the game runs: the player's choice in Pinedra Collection (settings/all.cfg's cpu_mhz=;
# this game's own line wins, settings.sh's PND_CPU_FORCE), set through Pinedra's library, which knows the kernel's
# order for it, and put back when the game ends. The game's speed was measured at 1000 MHz.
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
export PND_VR2=1 PND_WAIT_NAP=100 PND_GAME_RT=3
if [ "$V" = dc ]; then
    # whole frames, 60 a second: this program's own default is a field a frame, which is softer on HDMI
    PND_VR2_FIELD=0 "$PKG/dc/crazytaxi-dc" --data "$D/dc" --vmu "$D/dc/vmu" --headless
else
    # the recording that keeps the attract mode's demo drives on the cabinet's route at full speed: ours, not the game's
    PND_DEMO_PIN="$PKG/arcade/demo_pin.bin" "$PKG/arcade/crzytaxi" --data "$D/arcade" --headless
fi
s=$?
back
[ "$s" = 3 ] && s=75        # the program's "my core is gone" is the daemon's 75: another core was loaded, not a fault
exit "$s"

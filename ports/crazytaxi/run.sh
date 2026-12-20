#!/bin/sh
# Crazy Taxi, the arcade game (NAOMI), on the Pinedra SPEC VR2 core: the daemon starts this when that core is loaded
# as "p_Crazy Taxi Arcade" (pinedra/cores.txt). The program is the game itself, built to run on the ARM; the core
# draws for it. The data folder (settings.sh's pnd_data, /media/fat/games/pinedra/crazytaxi unless Pinedra Collection
# moved it) holds the player's own ROM files, crzytaxi.zip and naomi.zip as MAME names them, and what prepare.py
# makes from them at the first start: the ROM board's image, the BIOS ROM and the machine as the BIOS hands it to
# the game. The game keeps its settings and scores there too (eeprom.bin, sram.bin). Nothing of the game is in
# Pinedra's package: the program comes from its own repository when the game is installed (source.txt).
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-crazytaxi}"
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 1
[ -x "$PKG/crzytaxi" ] || { echo "run.sh: the game's program is not installed ($PKG/crzytaxi)"; exit 1; }
if [ ! -f "$D/prepared" ]; then
    echo "run.sh: the game's files are made from the ROM files in $D (about half a minute)"
    python3 "$PKG/prepare.py" "$D/crzytaxi.zip" "$D/naomi.zip" "$D" || exit 1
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
# the recording that keeps the attract mode's demo drives on the cabinet's route at full speed: ours, not the game's
export PND_DEMO_PIN="$PKG/demo_pin.bin"
export PND_VR2=1 PND_WAIT_NAP=100 PND_GAME_RT=3
"$PKG/crzytaxi" --data "$D" --headless
s=$?
back
[ "$s" = 3 ] && s=75        # the program's "my core is gone" is the daemon's 75: another core was loaded, not a fault
exit "$s"

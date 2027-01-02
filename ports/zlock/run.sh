#!/bin/sh
cd "$(dirname "$0")" || { echo "Z-LOCK: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-zlock}"
D=${pnd_data:?Pinedra Collection settings.sh did not provide the data folder}
[ "${pnd_data_ok-1}" ] || { echo "Z-LOCK: the drive with $D is not there" >&2; exit 1; }
# Check the files opened by sndINIT and the patterns parsed at startup.
for f in title.bmp edificio.bmp attract01.dat bullet00.xml \
    zlock01.ogg zlock02.ogg zlock03.ogg zlock04.ogg zlock05.ogg \
    se_lock_on.wav se_spshot.wav se_sdest.wav se_edmg.wav se_edest1.wav \
    se_edest2.wav se_edest3.wav voice_ok.wav voice_over.wav voice_extend.wav voice_warring.wav; do
    [ -f "$D/$f" ] && [ -s "$D/$f" ] || { echo "Z-LOCK: no $f in $D (Pinedra Collection's Get the game)" >&2; exit 1; }
done
for n in 1 2 3 4 5 6 7 8; do
    for f in "bullet0$n.xml" "bulletzako0$n.xml"; do
        [ -f "$D/$f" ] && [ -s "$D/$f" ] || { echo "Z-LOCK: no $f in $D" >&2; exit 1; }
    done
done
export PND_VSYNC="${PND_VSYNC:-1}"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D" || { echo "Z-LOCK: $D can't be opened" >&2; exit 1; }
exec "$PKG/zlock" "$@"

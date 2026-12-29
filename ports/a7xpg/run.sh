#!/bin/sh
cd "$(dirname "$0")" || { echo "A7Xpg: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-a7xpg}"
D=${pnd_data:?Pinedra Collection settings.sh did not provide the data folder}
[ "${pnd_data_ok-1}" ] || { echo "A7Xpg: the drive with $D is not there" >&2; exit 1; }
# Check the files before opening the window.
for f in images/title.bmp sounds/accel.wav sounds/bgm1.ogg \
    sounds/bgm2.ogg sounds/bgm3.ogg sounds/boost.wav \
    sounds/enemyapp.wav sounds/enemycrash.wav sounds/extend.wav \
    sounds/getgold.wav sounds/invfast.wav sounds/invincible.wav \
    sounds/miss.wav sounds/stageend.wav sounds/stagestart.wav \
    sounds/startinv.wav; do
    [ -f "$D/$f" ] && [ -s "$D/$f" ] || {
        echo "A7Xpg: missing or empty $f in $D (Pinedra Collection's Get the game)" >&2
        exit 1
    }
done
mkdir -p "$D/replay" || { echo "A7Xpg: $D can't be written" >&2; exit 1; }
export PND_VSYNC="${PND_VSYNC:-1}"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
case "$PND_MODE" in
    480x360|640x360|640x480|720x540|960x540) ;;
    *) PND_MODE=640x480 ;;
esac
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D" || { echo "A7Xpg: $D can't be opened" >&2; exit 1; }
exec "$PKG/a7xpg" "$@"

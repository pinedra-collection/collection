#!/bin/sh
cd "$(dirname "$0")" || { echo "Titanion: its program folder can't be opened" >&2; exit 1; }
PKG=$PWD
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-titanion}"
D=${pnd_data:?Pinedra Collection settings.sh did not provide the data folder}
[ "${pnd_data_ok-1}" ] || { echo "Titanion: the drive with $D is not there" >&2; exit 1; }
# Check the files shipped in the data archive before SDL opens the window.
for f in images/title.bmp images/ttn_icon32.bmp \
    sounds/chunks/shot.wav sounds/chunks/explosion1.wav sounds/chunks/explosion2.wav \
    sounds/chunks/explosion3.wav sounds/chunks/tractor.wav sounds/chunks/flying_down.wav \
    sounds/chunks/player_explosion.wav sounds/chunks/flick.wav sounds/chunks/extend.wav \
    sounds/musics/ttn1.ogg sounds/musics/ttn2.ogg sounds/musics/ttn3.ogg; do
    [ -f "$D/$f" ] && [ -s "$D/$f" ] || {
        echo "Titanion: missing or empty $f in $D (Pinedra Collection's Get the game)" >&2
        exit 1
    }
done
mkdir -p "$D/replay" || { echo "Titanion: $D can't be written" >&2; exit 1; }
export PND_VSYNC="${PND_VSYNC:-1}"
export PND_MODE="${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}"
# Pinedra Collection's Show FPS: the driver's counter (the game has none)
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# the program reads its files from the folder it starts in
cd "$D" || { echo "Titanion: $D can't be opened" >&2; exit 1; }
# SDL uses PND_MODE for the desktop size. A window would stay at 640x480.
exec "$PKG/titanion" -fullscreen "$@"

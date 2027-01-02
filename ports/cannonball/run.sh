#!/bin/sh
# Cannonball (the OutRun engine) on Pinedra: the daemon starts this when the core is loaded as "p_Cannonball" (pinedra/cores.txt).
# Nothing of the game is in this package: the ROM set is the player's own .zip in the data
# folder (settings.sh's pnd_data, /media/fat/games/pinedra/cannonball unless Pinedra Collection moved it). The program
# (Cannonball's own SDL2 / OpenGL build) is in port/. What the game writes (scores in save/, game.log) goes in the data folder.
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-cannonball}"
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 1
[ -x "$PKG/port/cannonball" ] || { echo "run.sh: the program is not installed ($PKG/port/cannonball)"; exit 1; }
# The ROM set laid out, where it is not yet (Pinedra Collection does it right after its install: prepare.sh)
[ -f "$D/prepared" ] || { out=$(sh "$PKG/prepare.sh") || { echo "$out" | tail -n 1; exit 1; }; }
export LD_LIBRARY_PATH=/media/fat/pinedra/lib SDL_VIDEODRIVER=pinedra LD_BIND_NOW=1
# the size is the player's choice (Pinedra Collection's Resolution row; 640 x 480 without, which a 15 kHz CRT shows)
export PND_MODE=${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}
# Show FPS: the driver's counter
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
mkdir -p "$D/save"
# the picture follows the window: a 4:3 one (Pinedra Collection's 640 x 480) is filled by the 4:3 picture, a wider one by
# the 16:9 widescreen picture
W=${PND_MODE%x*}; H=${PND_MODE#*x}
if [ $((W * 3)) -le $((H * 4)) ]; then ws=0; else ws=1; fi
# Cannonball's own config.xml (port/res/config.xml, as its author ships it), kept in the data folder: the game saves the
# player's changes there (widescreen, scanlines, controls). The first time the picture follows the window; every start sets
# where the data lies and the full-screen window again
# Free play is a row of Pinedra Collection's page for the game (freeplay_cb, On without)
fp=$(sed -n 's/^freeplay_cb=\([0-9]\).*/\1/p' "/media/fat/pinedra/settings/${PND_GAME:-cannonball}.cfg" 2> /dev/null | head -n 1)
CFG=$D/config.xml
new=
[ -f "$CFG" ] || { cp "$PKG/port/res/config.xml" "$CFG" && new=1; }
sed -e "s#<rompath>[^<]*</rompath>#<rompath>$D/cannonball/</rompath>#" \
    -e "s#<respath>[^<]*</respath>#<respath>$D/cannonball/res/</respath>#" \
    -e "s#<savepath>[^<]*</savepath>#<savepath>$D/save/</savepath>#" \
    -e "s#<mode>[^<]*</mode>#<mode>1</mode>#" \
    -e "s#<freeplay>[^<]*</freeplay>#<freeplay>${fp:-1}</freeplay>#" \
    ${new:+-e "s#<widescreen>[^<]*</widescreen>#<widescreen>$ws</widescreen>#"} \
    "$CFG" > "$CFG.new" && mv "$CFG.new" "$CFG"
# The log is written in /tmp (RAM) and copied to the data folder at the end: a card or a USB drive mounted sync takes about
# 13 ms for a line (Pinedra SDK guide, "Debugging and measuring")
LOG=/tmp/cannonball.log
: > "$LOG"
cd "$D/cannonball" || exit 1
"$PKG/port/cannonball" -cfgfile "$CFG" >> "$LOG" 2>&1 &
pid=$!
# SIGTERM (the player loaded another core) goes on to the program, which leaves by itself
trap 'kill -TERM $pid 2> /dev/null' TERM HUP INT
wait $pid; s=$?
[ $s -gt 128 ] && kill -0 $pid 2> /dev/null && { wait $pid; s=$?; }
cp "$LOG" "$D/game.log" 2> /dev/null
exit $s

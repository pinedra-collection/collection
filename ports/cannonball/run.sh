#!/bin/sh
# Cannonball (the OutRun engine) on the Pinedra GPU, started by pinedrad.sh when the core "p_Cannonball" loads (cores.txt).
# Select+Start exits. Select = coin, Start = start. The game's own menu (Pause) has its settings.
# Nothing of the game is in this package: the ROM set (and optional track1-4.wav) are the player's own .zip in the data
# folder (settings.sh's pnd_data, /media/fat/games/pinedra/cannonball unless Pinedra Collection moved it). The program
# (lr_pnd and the Cannonball core) is in port/. What the game writes (scores, save/, game.log) goes in the data folder.
cd "$(dirname "$0")"
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-cannonball}"
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 1
[ -x "$PKG/port/lr_pnd" ] || { echo "run.sh: the program is not installed ($PKG/port/lr_pnd)"; exit 1; }
# The ROM set laid out, where it is not yet (Pinedra Collection does it right after its install: prepare.sh)
[ -f "$D/prepared" ] || { out=$(sh "$PKG/prepare.sh") || { echo "$out" | tail -n 1; exit 1; }; }
export LD_LIBRARY_PATH=/media/fat/pinedra/lib SDL_VIDEODRIVER=pinedra LD_BIND_NOW=1
# the size is the player's choice (Pinedra Collection's Resolution row; 640 x 480 without, which a 15 kHz CRT shows)
export PND_MODE=${PND_MODE:-${pnd_w:-640}x${pnd_h:-480}}
# Show FPS: the driver's counter
[ "${pnd_fps:-0}" = 1 ] && export PND_HUD="${PND_HUD-1}"
# a/s/d/f/q/w = libretro A/B/X/Y/L/R: B accelerates, Y brakes, X/A gears, L view
export PND_PAD_KEYS="a=a,b=s,x=d,y=f,l=q,r=w,select=escape,start=return,up=up,down=down,left=left,right=right"
mkdir -p "$D/save"
# the picture follows the window: a 4:3 one (Pinedra Collection's 640 x 480) is filled by the 4:3 picture, a wider one by
# the 16:9 widescreen picture. options.txt, read next, wins
W=${PND_MODE%x*}; H=${PND_MODE#*x}
if [ $((W * 3)) -le $((H * 4)) ]; then ws=OFF; else ws=ON; fi
opts="
opt.cannonball_video_widescreen=$ws"
if [ -f "$D/options.txt" ]; then   # optional: Cannonball core options, key=value a line
  while IFS='=' read -r k v; do
    case $k in ''|'#'*) continue ;; esac
    [ -n "$v" ] && opts="$opts
opt.$k=$v"
  done < "$D/options.txt"
fi
: > "$D/game.log"
# $D/cannonball/rom.path does not exist: lr_pnd only takes its folder as the one the core finds the ROMs in
set -- "$PKG/port/cannonball_libretro.so" "$D/cannonball/rom.path" system="$D" save="$D/save" log="$D/game.log" fps_log=1 audio_ms=90 vthread=1 gpu=1
OLDIFS=$IFS; IFS='
'; for o in $opts; do [ -n "$o" ] && set -- "$@" "$o"; done; IFS=$OLDIFS
exec "$PKG/port/lr_pnd" "$@" >> "$D/game.log" 2>&1

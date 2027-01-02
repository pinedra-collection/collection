#!/bin/sh
# Carmageddon (Stainless, 1997) on the Pinedra GPU: the daemon starts this when Pinedra's core is loaded as
# "p_Carmageddon" (pinedra/cores.txt). The program is Dethrace, the open reimplementation of the game, with
# BRender's OpenGL driver drawing through fixed-function OpenGL 1.x in the game's 3dfx mode: WindyCityJess's port.
# It comes from its release when the game is installed (source.txt), beside this script.
#
# The data folder (settings.sh's pnd_data, /media/fat/games/pinedra/carmageddon unless Pinedra Collection moved it):
#   DATA/            the game's DATA folder, whole (GENERAL.TXT is in it); the game keeps its options and its saved
#                    games in it (DATA/OPTIONS.TXT, DATA/SAVEGAME)
#   MUSIC/           not needed: the CD's music as GOG has it, Track02.ogg to Track09.ogg
#   SPLATPAK/        the Splat Pack's DATA and MUSIC folders (splat.sh)
#   config/          Dethrace's own settings file
cd "$(dirname "$0")"
export LD_LIBRARY_PATH=/media/fat/pinedra/lib
[ -f /media/fat/pinedra/settings.sh ] && . /media/fat/pinedra/settings.sh "${PND_GAME:-carmageddon}"
PKG=$PWD
D=${pnd_data:-$PWD/data}
[ "${pnd_data_ok-1}" ] || exit 1
[ -x "$PKG/dethrace" ] || { echo "run.sh: the game's program is not installed ($PKG/dethrace)"; exit 1; }
# the Splat Pack (splat.sh) is a second game in a folder of its own, which the program takes by this name
if [ "${PND_GAME:-carmageddon}" = splatpack ]; then
    export DETHRACE_PND_GAME=SPLAT
    [ -f "$D/SPLATPAK/DATA/GENERAL.TXT" ] ||
        { echo "run.sh: no Splat Pack files in $D/SPLATPAK (its DATA folder, with GENERAL.TXT in it)"; exit 1; }
else
    export DETHRACE_PND_GAME=CARMA
    [ -f "$D/DATA/GENERAL.TXT" ] ||
        { echo "run.sh: no game files in $D (Carmageddon's DATA folder, with GENERAL.TXT in it)"; exit 1; }
fi
cd "$D" || exit 1
mkdir -p config
# Dethrace keeps its settings below XDG_CONFIG_HOME: in the data folder, so that Move takes them along
export XDG_CONFIG_HOME="$D/config"
# the pad: the program puts Pinedra's buttons (A, B, X, Y, L, R, Select, Start, as MiSTer's own map has them) onto
# the game's: B accelerate, Y brake, A handbrake, X change view, L repair, R map, Select recover, Start pause; in the
# menus A takes and B goes back. Any pad plays
export MISTER_HYBRID_PND_ANYPAD=1
# vertical sync as the player set it in Pinedra Collection (on without a choice)
[ -z "$PND_VSYNC" ] || export DETHRACE_PND_VSYNC=$PND_VSYNC
# the 2D (HUD, pratcam, menus) from the game's 320 x 200 art over the 640 x 480 3D: 60 pictures a second in a race
# where the 640 x 480 art gives about 55. CARMAGEDDON_HUD=640 for the sharper 2D
case "${CARMAGEDDON_HUD:-320}" in 640) export DETHRACE_GL1_HUD_LOWRES=0 ;; *) export DETHRACE_GL1_HUD_LOWRES=1 ;; esac
exec env -u HOME -u XDG_DATA_HOME "$PKG/dethrace" --dir "$D" --opengl "$@"

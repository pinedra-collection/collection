#!/bin/sh
# Carmageddon Splat Pack (Stainless, 1997) on the Pinedra GPU: run.sh with the Splat Pack's data (SPLATPAK/ of the
# data folder: its DATA and MUSIC folders). Arguments go to the program.
export PND_GAME="${PND_GAME:-splatpack}"  # its own settings (settings.sh)
exec "$(dirname "$0")/run.sh" "$@"

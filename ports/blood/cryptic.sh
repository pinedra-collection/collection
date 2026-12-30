#!/bin/sh
# Blood: Cryptic Passage (Sunstorm Interactive's add-on of 1997) on the Pinedra GPU: run.sh with the add-on's files
# (cryptic/ of the data folder: CRYPTIC.INI, its maps and its two art files) before the game's own, and saved games
# of its own (pinedra-cp/). Arguments go to the engine.
export PND_GAME="${PND_GAME:-cryptic}"  # its own settings (settings.sh)
exec "$(dirname "$0")/run.sh" "$@"

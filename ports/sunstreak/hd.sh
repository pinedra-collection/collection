#!/bin/sh
# Sunstreak HD on the Pinedra GPU: run.sh with the edition drawn at 640 x 360. Its own settings (settings.sh),
# the same scores and ghosts.
export PND_GAME="${PND_GAME:-sunstreak-hd}"
export SUNSTREAK_EDITION=hd
exec "$(dirname "$0")/run.sh" "$@"

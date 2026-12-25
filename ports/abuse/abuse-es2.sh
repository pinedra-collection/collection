#!/bin/sh
# Use the regular installation and its display preferences. Keep this
# renderer's saves, effects and performance recorder separate.
cd "$(dirname "$0")" || exit 1
PKG=$PWD
PND_DIR=abuse
# Give settings.sh its own arguments even on shells that ignore arguments to dot.
load_settings() { . "$PKG/../settings.sh"; }
load_settings abuse
[ "${pnd_data_ok:-0}" = 1 ] || exit 1
D=$pnd_data
DATA=$D
[ -f "$DATA/abuse.lsp" ] || DATA=$D/data
[ -f "$DATA/abuse.lsp" ] || { echo "Install Abuse in Pinedra Collection first." >&2; exit 1; }
ES2=$PKG/../es2core
[ -f "$ES2/lib/swrast_dri.so" ] || { echo "Abuse ES2 needs Pinedra's ES2 driver." >&2; exit 1; }

PROFILE="${D%/*}/abuse-es2"
export ABUSE_PATH="$DATA/" ABUSE_SAVE_PATH="$PROFILE/saves/" ABUSE_EFFECTS_FILE="$PROFILE/effects.txt"
export HOME="$ABUSE_SAVE_PATH"
mkdir -p "$PROFILE" || exit 1
if [ ! -d "$HOME" ]; then
    if [ -d "$D/saves" ]; then
        # Publish the seed only after a successful copy. Never overwrite later saves.
        seed=$(mktemp -d "$PROFILE/.seed.XXXXXX") || exit 1
        cp -R "$D/saves/." "$seed/" && mv "$seed" "$PROFILE/saves" || exit 1
    else
        mkdir -p "$HOME" || exit 1
    fi
fi
[ -e "$HOME/settings.toml" ] || cp "$PKG/settings.default.toml" "$HOME/settings.toml" || exit 1
if [ ! -e "$ABUSE_EFFECTS_FILE" ]; then
    effects=$D/effects.txt
    [ -f "$effects" ] || effects=$PKG/effects.default.txt
    cp "$effects" "$ABUSE_EFFECTS_FILE" || exit 1
fi

unset ABUSE_CACHE_PID ABUSE_BENCH ABUSE_PERF PND_PAD_KEYS PND_PAD_MOUSE
if grep -q '^recorder=on' "$ABUSE_EFFECTS_FILE"; then export ABUSE_PERF=1; fi
export LD_LIBRARY_PATH="$ES2/lib:$PKG/../lib" LIBGL_DRIVERS_PATH="$ES2/lib"
export EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=pinedra
export PND_MODE=640x480 PND_MSAA=0 PND_STICK_DPAD=0
export ABUSE_VIDEO_WIDTH=640 ABUSE_VIDEO_HEIGHT=480
export ABUSE_CRT_AREA=${PND_SAFE:-94} PND_SAFE=100
export ABUSE_ES2_INDEXED=${ABUSE_ES2_INDEXED:-1} ABUSE_ES2_HEAT=${ABUSE_ES2_HEAT:-1}
[ ! -x "$ES2/splash" ] || "$ES2/splash"
cd "$DATA" || exit 1
exec stdbuf -oL -eL "$PKG/abuse-es2" -nonet -size 384 240 -antialias "$@"

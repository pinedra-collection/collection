#!/bin/bash
# Exercise the normal Abuse entry with fake data and an ES2 engine stub.
set -eu
cd "$(dirname "$0")/../.."
test "$(grep '^p_Abuse' launcher/cores.txt)" = 'p_Abuse|abuse|run|pinedra/es2core/Pinedra ES2'
grep -Eq '^es2core .*\babuse\b' launcher/shared.txt
T=$(mktemp -d "${TMPDIR:-/tmp}/abuse-es2.XXXXXX")
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/abuse" "$T/es2core/lib" "$T/bin"
cp abuse/{run.sh,settings.default.toml,effects.default.txt} "$T/abuse/"
cat > "$T/settings.sh" <<'SH'
[ "$1" = abuse ] || exit 2
pnd_data="$GAMES/abuse"
pnd_data_ok=1
PND_SAFE=93
SH
cat > "$T/bin/stdbuf" <<'SH'
#!/bin/sh
shift 2
exec "$@"
SH
cat > "$T/bin/nice" <<'SH'
#!/bin/sh
[ "$1 $2" = '-n 15' ] || exit 1
shift 2
exec "$@"
SH
cat > "$T/abuse/abuse-cache" <<'SH'
#!/bin/sh
[ "$1" = --parent ] && [ -n "$2" ] && echo "$PWD" > "$GAMES/cache-ran"
SH
cat > "$T/abuse/abuse-es2" <<'SH'
#!/bin/sh
set -eu
test "$ABUSE_CRT_AREA" = 93 && test "$PND_SAFE" = 100 || exit 3
test "$GALLIUM_DRIVER" = pinedra
test "$EGL_PLATFORM" = surfaceless
test -f "$LIBGL_DRIVERS_PATH/swrast_dri.so"
test "${LD_LIBRARY_PATH%%:*}" = "$LIBGL_DRIVERS_PATH"
test "$ABUSE_PATH" = "$PWD/"
test "$HOME" = "$GAMES/abuse/saves/"
test "$ABUSE_SAVE_PATH" = "$HOME"
test "$ABUSE_EFFECTS_FILE" = "$GAMES/abuse/effects.txt"
test "$*" = "-nonet -size 384 240 -antialias sample"
test -f "$HOME/settings.toml"
test -f "$ABUSE_EFFECTS_FILE"
if [ "${ABUSE_MUSIC_CACHE:-1}" = 1 ]; then
    test -n "$ABUSE_CACHE_PID"
else
    test -z "${ABUSE_CACHE_PID:-}"
fi
echo "$PWD" > "$GAMES/launched"
SH
chmod +x "$T/bin/"* "$T/abuse/abuse-cache" "$T/abuse/abuse-es2"
export PATH="$T/bin:$PATH"
export GAMES="$T/manual install"
mkdir -p "$GAMES/abuse/data" "$GAMES/abuse/saves"
run() { sh "$T/abuse/run.sh" sample; }
if run 2>/dev/null; then exit 1; fi
touch "$GAMES/abuse/data/abuse.lsp"
if run 2>/dev/null; then exit 1; fi
test ! -e "$GAMES/launched" && test ! -e "$GAMES/abuse/effects.txt" || exit 1
touch "$T/es2core/lib/swrast_dri.so"

# An upgrade must keep the player's existing save, preferences and cached music.
mkdir -p "$GAMES/abuse/data/music/fluidr3"
echo original > "$GAMES/abuse/saves/save0001.spe"
echo preferences > "$GAMES/abuse/saves/settings.toml"
echo custom > "$GAMES/abuse/effects.txt"
echo song > "$GAMES/abuse/data/music/fluidr3/test.ogg"
run
grep -Fxq "$GAMES/abuse/data" "$GAMES/launched"
for i in {1..50}; do
    [ -s "$GAMES/cache-ran" ] && break
    sleep 0.1
done
cmp "$GAMES/launched" "$GAMES/cache-ran"
grep -qx original "$GAMES/abuse/saves/save0001.spe"
grep -qx preferences "$GAMES/abuse/saves/settings.toml"
grep -qx custom "$GAMES/abuse/effects.txt"
grep -qx song "$GAMES/abuse/data/music/fluidr3/test.ogg"
test ! -e "$GAMES/abuse-es2"

# Fresh data at the top level. Defaults are seeded only once.
export GAMES="$T/fresh" ABUSE_MUSIC_CACHE=0
mkdir -p "$GAMES/abuse"
touch "$GAMES/abuse/abuse.lsp"
run
grep -Fxq "$GAMES/abuse" "$GAMES/launched"
cmp "$GAMES/abuse/effects.txt" "$T/abuse/effects.default.txt"
cmp "$GAMES/abuse/saves/settings.toml" "$T/abuse/settings.default.toml"
echo changed > "$GAMES/abuse/effects.txt"
run
grep -qx changed "$GAMES/abuse/effects.txt"
test ! -e "$GAMES/cache-ran"
test ! -e "$GAMES/abuse-es2"
echo "Abuse ES2 launch and profile OK"

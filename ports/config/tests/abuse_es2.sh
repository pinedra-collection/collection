#!/bin/bash
# Check the two supported asset layouts and the independent ES2 profile without game data.
set -eu
cd "$(dirname "$0")/../.."
T=$(mktemp -d "${TMPDIR:-/tmp}/abuse-es2.XXXXXX")
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/abuse" "$T/es2core/lib" "$T/bin"
cp abuse/{abuse-es2.sh,settings.default.toml,effects.default.txt} "$T/abuse/"
touch "$T/es2core/lib/swrast_dri.so"
cat > "$T/settings.sh" <<'SH'
[ "$1" = abuse ] && [ "$PND_DIR" = abuse ] || exit 2
pnd_data="$GAMES/abuse"
pnd_data_ok=1
PND_SAFE=93
SH
cat > "$T/bin/stdbuf" <<'SH'
#!/bin/sh
shift 2
exec "$@"
SH
cat > "$T/abuse/abuse-es2" <<'SH'
#!/bin/sh
set -eu
test "$ABUSE_CRT_AREA" = 93 && test "$PND_SAFE" = 100 || exit 3
test "$GALLIUM_DRIVER" = pinedra
test "$ABUSE_PATH" = "$PWD/"
test "$HOME" = "$GAMES/abuse-es2/saves/"
test "$ABUSE_SAVE_PATH" = "$HOME"
test "$ABUSE_EFFECTS_FILE" = "$GAMES/abuse-es2/effects.txt"
test "$*" = "-nonet -size 384 240 -antialias sample"
test "$ABUSE_ES2_INDEXED" = 1
test "$ABUSE_ES2_HEAT" = 1
test -f "$HOME/settings.toml"
test -f "$ABUSE_EFFECTS_FILE"
SH
chmod +x "$T/bin/stdbuf" "$T/abuse/abuse-es2"
export PATH="$T/bin:$PATH"
export GAMES="$T/manual install"
mkdir -p "$GAMES/abuse/data" "$GAMES/abuse/saves"
run() { sh "$T/abuse/abuse-es2.sh" sample; }
if run 2>/dev/null; then exit 1; fi
test ! -d "$GAMES/abuse-es2"
touch "$GAMES/abuse/data/abuse.lsp"
echo original > "$GAMES/abuse/saves/save0001.spe"
echo custom > "$GAMES/abuse/effects.txt"
run
cmp "$GAMES/abuse/saves/save0001.spe" "$GAMES/abuse-es2/saves/save0001.spe"
cmp "$GAMES/abuse/effects.txt" "$GAMES/abuse-es2/effects.txt"
echo changed > "$GAMES/abuse-es2/saves/save0001.spe"
echo separate > "$GAMES/abuse-es2/effects.txt"
run
grep -qx original "$GAMES/abuse/saves/save0001.spe"
grep -qx custom "$GAMES/abuse/effects.txt"
grep -qx changed "$GAMES/abuse-es2/saves/save0001.spe"
grep -qx separate "$GAMES/abuse-es2/effects.txt"
export GAMES="$T/fresh"
mkdir -p "$GAMES/abuse"
touch "$GAMES/abuse/abuse.lsp"
run
cmp "$GAMES/abuse-es2/effects.txt" "$T/abuse/effects.default.txt"
cmp "$GAMES/abuse-es2/saves/settings.toml" "$T/abuse/settings.default.toml"
echo "Abuse ES2 profiles OK"

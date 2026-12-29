#!/bin/bash
# Vertical sync's default is the same in settings.sh as in config.c (vsync_default, the titles'
# vsync = "game") for every game of GAMES, on for a title neither knows and none for the benchmarks.
set -eu
cd "$(dirname "$0")/.."
T=$(mktemp -d "${TMPDIR:-/tmp}/title_lists.XXXXXX")
trap 'rm -rf "$T"' EXIT
fail=0
no() { echo "title_lists: $*"; fail=1; }

sed "s#/media/fat#$T#g" ../launcher/settings.sh > "$T/settings.sh"
mkdir -p "$T/pinedra"
# settings.sh's default for a game: 1, or nothing for the game's own choice
vsync() { (unset PND_VSYNC; cd "$T"; set +eu; . ./settings.sh "$1" > /dev/null 2>&1; printf '%s' "${PND_VSYNC:-}"); }
ids=$(sed -n 's/^    { "\([a-z0-9-]*\)", .*/\1/p' gen/games.inc)
own=$(sed '/^\/\*/d' gen/vsync_game.inc | grep -o '"[a-z0-9-]*"' | tr -d '"')
[ "$(wc -l <<< "$ids")" -ge 50 ] || no "GAMES not read from gen/games.inc"
[ -n "$own" ] || no "vsync_default's list not read from gen/vsync_game.inc"
for id in $ids; do
    want=1
    ! grep -qx -- "$id" <<< "$own" || want=
    got=$(vsync "$id")
    [ "$got" = "$want" ] || no "$id: Vertical sync '$got' in settings.sh, '$want' in config.c"
done
for id in $own; do grep -qx -- "$id" <<< "$ids" || no "$id: in vsync_default's list, not in GAMES"; done
[ "$(vsync a-new-title)" = 1 ] || no "a new title: not on"
[ -z "$(vsync bench)" ] || no "the benchmarks: not the caller's"

[ "$fail" = 0 ] && echo "title_lists: ok"
exit "$fail"

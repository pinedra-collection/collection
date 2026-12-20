#!/bin/bash
# pinedra_engine.py prepare: a game folder's own prepare.sh run with its lines as the progress, its last line as the
# reason when it fails, and nothing done for a folder without one.
set -eu
cd "$(dirname "$0")/../../launcher"
T=$(mktemp -d "${TMPDIR:-/tmp}/prepare.XXXXXX")
trap 'rm -rf "$T"' EXIT
G=$T/pinedra/game
mkdir -p "$G"
run() { PND_FAT=$T PYTHONDONTWRITEBYTECODE=1 python3 pinedra_engine.py prepare game; }
[ "$(run)" = ok ]                               # no prepare.sh: nothing to do
printf '#!/bin/sh\necho "expect 3"\necho one\necho two\necho three\ntouch "$(dirname "$0")/made"\n' > "$G/prepare.sh"
run > "$T/out"
[ "$(sed -n 1p "$T/out")" = "phase 4" ]
grep -qx "files 0 3 0 3" "$T/out" && grep -qx "files 3 3 3 3" "$T/out"
[ "$(tail -n 1 "$T/out")" = ok ] && [ -f "$G/made" ]
# nothing to make: no window's worth of progress, and still ok
printf '#!/bin/sh\necho "expect 0"\n' > "$G/prepare.sh"
[ "$(run)" = ok ]
# it fails: its last line is the reason
printf '#!/bin/sh\necho "expect 2"\necho one\necho "the set is another revision"\nexit 1\n' > "$G/prepare.sh"
if run > "$T/out"; then exit 1; fi
[ "$(tail -n 1 "$T/out")" = "error the set is another revision" ]
# a version named: the script gets it as its argument, and a name that is no plain word is refused
printf '#!/bin/sh\necho "expect 1"\necho "making $1"\necho "$1" > "$(dirname "$0")/asked"\n' > "$G/prepare.sh"
PND_FAT=$T PYTHONDONTWRITEBYTECODE=1 python3 pinedra_engine.py prepare game dc > "$T/out"
[ "$(tail -n 1 "$T/out")" = ok ] && [ "$(cat "$G/asked")" = dc ]
run > "$T/out"
[ "$(tail -n 1 "$T/out")" = ok ] && [ -z "$(cat "$G/asked")" ]
if PND_FAT=$T PYTHONDONTWRITEBYTECODE=1 python3 pinedra_engine.py prepare game 'dc; true' > "$T/out"; then exit 1; fi
grep -q "^error not a version's name" "$T/out"

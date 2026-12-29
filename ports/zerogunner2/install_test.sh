#!/bin/bash
# Zero Gunner 2's install rule, on made-up files: the arcade game's ROM set as MAME names it, into the data folder as
# it is; nothing else of the install folder.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/zg2inst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" zerogunner2 zerogunner2 "$T/tools" "$@" > "$T/plan"; }
# another game's set: nothing to take
touch "$T/install/zerogu3.zip"
plan
grep -q "plan: 0 files" "$T/plan"
# the set, in another case
touch "$T/install/ZEROGU2.ZIP"
plan install
grep -q "plan: 1 files" "$T/plan"
test -f "$T/zerogunner2/zerogu2.zip"
test ! -e "$T/zerogunner2/zerogu3.zip"

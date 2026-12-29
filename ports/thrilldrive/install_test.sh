#!/bin/bash
# Thrill Drive's install rule, on made-up files
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/thrilldriveinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" "$1" "$1" "$T/tools" "${@:2}" > "$T/plan"; }
# another set of the board is not taken for it
touch "$T/install/sscope.zip"
plan thrilldrive
grep -q "plan: 0 files" "$T/plan"
touch "$T/install/THRILLD.ZIP"
plan thrilldrive install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/thrilldrive/thrilld.zip"
touch "$T/install/thrilldgeu.zip"
plan thrilldrive install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/thrilldrive/thrilldgeu.zip"

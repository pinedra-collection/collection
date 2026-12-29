#!/bin/bash
# Chaos Field's install rule, on made-up files: the GD-ROM's dump and the set's zip, both needed, into the game's
# folder as they are.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/cfinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" "$1" "$1" "$T/tools" "${@:2}" > "$T/plan"; }
touch "$T/install/gdl-0025.chd"
plan chaosfield
grep -q "complete 0, missing 'cfield.zip'" "$T/plan"
touch "$T/install/cfield.zip"
plan chaosfield install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/chaosfield/gdl-0025.chd"
test -f "$T/chaosfield/cfield.zip"
test ! -e "$T/chaosfield/naomi.zip"
# the BIOS set comes along when it is there
rm -rf "$T/chaosfield"
touch "$T/install/gdl-0025.chd" "$T/install/cfield.zip" "$T/install/naomi.zip"
plan chaosfield install
grep -q "complete 1, missing ''" "$T/plan"
test -f "$T/chaosfield/naomi.zip"
# another game's GD-ROM is not taken for it
rm -rf "$T/chaosfield" "$T/install"/*
touch "$T/install/gdl-0035.chd" "$T/install/cfield.zip"
plan chaosfield
grep -q "complete 0, missing 'gdl-0025.chd'" "$T/plan"

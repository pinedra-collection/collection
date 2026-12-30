#!/bin/bash
# An .iso or .bin is matched by size, any file name, a .chd by its name
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/cvx.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
plan() { "$T/insttest" "$T" cvx cvx "$T/tools" "$@" > "$T/plan"; }
truncate -s 1883996161 "$T/install/Code Veronica X (Europe).iso"
truncate -s 5000 "$T/install/cvx.bin"
plan install
grep -q "plan: 0 files, .*complete 0" "$T/plan"
test -f "$T/install/Code Veronica X (Europe).iso" && test -f "$T/install/cvx.bin" && test ! -e "$T/cvx/cvx.iso"
truncate -s 1883996160 "$T/install/Player's \"own\" copy.ISO"
plan install
grep -q "plan: 1 files, .*complete 1" "$T/plan"
test -f "$T/cvx/cvx.iso" && test -f "$T/install/Code Veronica X (Europe).iso"
rm -rf "$T/cvx"
truncate -s 1883996160 "$T/install/disc.bin"
plan install
test -f "$T/cvx/cvx.bin" && test -f "$T/install/cvx.bin"
rm -rf "$T/cvx" "$T/install/cvx.bin"
truncate -s 5000 "$T/install/Resident Evil - Code - Veronica (USA) (Disc 1).chd" "$T/install/cvx.chd"
plan install
grep -q "plan: 0 files, .*complete 0" "$T/plan"
test ! -e "$T/cvx/cvx.chd"
truncate -s 5000 "$T/install/Resident Evil - Code - Veronica X (USA).chd"
plan install
grep -q "plan: 1 files, .*complete 1" "$T/plan"
test -f "$T/cvx/cvx.chd" && test -f "$T/install/Resident Evil - Code - Veronica (USA) (Disc 1).chd" && test -f "$T/install/cvx.chd"
echo "cvx_install: ok"

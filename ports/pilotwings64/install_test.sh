#!/bin/bash
# A cartridge with the right name and size but the wrong content must stay in install/.
set -eu
cd "$(dirname "$0")/../config"
T=$(mktemp -d "${TMPDIR:-/tmp}/pwinst.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread
mkdir -p "$T/install" "$T/tools"
truncate -s 8388608 "$T/install/Pilot's copy.Z64"
touch "$T/install/short.v64"
"$T/insttest" "$T" pilotwings64 pilotwings64 "$T/tools" install > "$T/plan"
grep -q 'plan: 0 files, .*complete 0' "$T/plan"
test -f "$T/install/Pilot's copy.Z64"
test ! -f "$T/pilotwings64/pilotwings64.rom"
echo "pilotwings64_install: ok"

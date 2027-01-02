#!/bin/bash
# Run Collection's actual scan and file placement against synthetic inputs.
set -eu
cd "$(dirname "$0")/../config"
t=$(mktemp -d "${TMPDIR:-/tmp}/forsaken.XXXXXX")
trap 'rm -rf "$t"' EXIT
mkdir "$t/tools"
# Pin the two sparse stand-ins instead of shipping any game data.
truncate -s 216715632 "$t/standin.bin"
truncate -s 188704768 "$t/standin.iso"
pin() { sha256sum "$1" | cut -c1-64; }
${CC:-cc} -O1 -w "-DFORSAKEN_SHA256=\"$(pin "$t/standin.bin")\"" \
    "-DFORSAKEN_ISO_SHA256=\"$(pin "$t/standin.iso")\"" \
    -o "$t/insttest" tests/insttest.c tr1psx.c -lpthread
plan() {
    "$t/insttest" "$t/$1" forsaken forsaken "$t/tools" install > "$t/plan"
    head -1 "$t/plan"
    grep -q "complete $2," "$t/plan"
}
for name in bad bin iso zip tree prepared; do
    mkdir -p "$t/$name/install" "$t/$name/forsaken"
done
echo wrong > "$t/bad/install/Forsaken.bin"
echo other > "$t/bad/install/other.zip"
cp "$t/standin.iso" "$t/bad/install/wrong.iso"
printf X | dd of="$t/bad/install/wrong.iso" conv=notrunc 2>/dev/null
plan bad 0
test "$(find "$t/bad/install" -type f | wc -l)" -eq 3
for ext in bin iso; do
    mv "$t/standin.$ext" "$t/$ext/install/Track 01.$ext"
    plan "$ext" 1
    test -f "$t/$ext/forsaken/incoming/Track 01.$ext"
done
echo zip > "$t/zip/install/Forsaken (USA).ZIP"
echo unrelated > "$t/zip/install/other.zip"
plan zip 1
grep -qx zip "$t/zip/forsaken/incoming/Forsaken (USA).ZIP"
test -f "$t/zip/install/other.zip"
for name in tree prepared; do
    src=$t/$name/install
    if [ "$name" = prepared ]; then src=$src/forsaken-us; fi
    mkdir -p "$src/DATA/LEVELS"
    echo marker > "$src/DATA/STATSMESSAGES.TXT"
    echo map > "$src/DATA/LEVELS/test.mxv"
    echo unrelated > "$src/game.exe"
    plan "$name" 1
    grep -qx map "$t/$name/forsaken/incoming/data/LEVELS/test.mxv"
    test -f "$src/game.exe"
done

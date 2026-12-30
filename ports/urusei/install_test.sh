#!/bin/bash
# Test both the real rejection rule and the successful move using a stand-in.
set -eu
cd "$(dirname "$0")/../config"
t=$(mktemp -d "${TMPDIR:-/tmp}/urusei.XXXXXX")
trap 'rm -rf "$t"' EXIT
name=Urusei-Yatsura-Koi-no-Survival-Birthday_FM-7_JA_Neo-Kobe-Release.zip
mkdir -p "$t/tools" "$t/install/game"
src=$t/install/game/$name
dst=$t/urusei/$name
truncate -s 3399199 "$src"
sum=$(sha256sum < "$src" | cut -d' ' -f1)
plan() {
    "$t/test" "$t" urusei urusei "$t/tools" install > "$t/plan"
    grep -q "^plan: $1 files, .*complete $2" "$t/plan" || { cat "$t/plan"; exit 1; }
}
${CC:-cc} -O1 -w -o "$t/test" tests/insttest.c tr1psx.c -lpthread
plan 0 0
test -f "$src" && test ! -f "$dst" || exit 1
${CC:-cc} -O1 -w -DURUSEI_SHA256="\"$sum\"" -o "$t/test" tests/insttest.c tr1psx.c -lpthread
truncate -s 100 "$src"
plan 0 0
test -f "$src"
truncate -s 3399199 "$src"
plan 1 1
test ! -e "$src"
echo "$sum  $dst" | sha256sum -c --quiet
plan 0 1
echo "urusei_install: ok"

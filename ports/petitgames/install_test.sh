#!/bin/bash
# Exercise every generated core mapping and dispatch with an empty data folder.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp "$here"/*.sh "$tmp/"
cat >"$tmp/petitgames" <<'STUB'
#!/bin/sh
printf '%s %s %s\n' "$1" "$PWD" "$PND_MODE"
STUB
chmod +x "$tmp/petitgames"
for id in sinecircus maztic skizone darumatron; do
    grep -Fq "|petitgames|$id" "$here/../launcher/cores.txt"
    result=$(pnd_data="$tmp/data" sh "$tmp/$id.sh")
    test "$result" = "$id $tmp/data 640x480"
done
test -d "$tmp/data"
test -z "$(ls -A "$tmp/data")"
if sh "$tmp/run.sh" invalid; then exit 1; fi

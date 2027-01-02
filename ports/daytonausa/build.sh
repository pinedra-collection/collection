#!/bin/bash
# build.sh - Daytona USA for Pinedra's package: the port's own release, pinned by its SHA-256. Nothing of it is built or carried here.
# The programs hold none of the games' code: they translate the player's own copy while it runs.
#
#     ports/daytonausa/build.sh WORKDIR
#
# Out: WORKDIR/daytonausa-mister/ with run.sh, prepare.sh, osd.txt, VERSION and source.txt ("URL SHA256 SIZE unpack")
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
URL=${DAY_URL-https://github.com/230-v/Daytona-USA-pinedra/releases/download/v1.0.1/daytonausa-mister-1.0.1.tar.gz}
SHA=${DAY_SHA-0ae08c0b0be25544fe57cb721bcf8d6866a3b905b66c9d9a971068d827ca2013}        # (DAY_URL and DAY_SHA: another package, for a rehearsal)
mkdir -p "$1"
W=$(cd "$1" && pwd)
PKG=${URL##*/}
[ -f "$W/$PKG" ] || curl -fsSL -m 300 -o "$W/$PKG" "$URL"
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
O=$W/daytonausa-mister
rm -rf "$O"
mkdir -p "$O"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
install -m 755 "$HERE/run.sh" "$O/run.sh"
install -m 755 "$HERE/prepare.sh" "$O/prepare.sh"
install -m 644 "$HERE/osd.txt" "$O/osd.txt"
cat "$O/source.txt"

#!/bin/bash
# build.sh - Virtual-On for Pinedra's package: the port's own release, pinned by its SHA-256. Nothing of it is built or carried here.
# The programs hold none of the games' code: they translate the player's own copy while it runs.
#
#     ports/virtualon/build.sh WORKDIR
#
# Out: WORKDIR/virtualon-mister/ with run.sh, prepare.sh, osd.txt, VERSION and source.txt ("URL SHA256 SIZE unpack")
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
URL=${VO_URL-https://github.com/230-v/Virtual-on-Pinedra/releases/download/v1.1.0/virtualon-mister-1.1.0.tar.gz}
SHA=${VO_SHA-364e66d6ffe2add2e93baf4ad0368dcfd36270c7aeb241fb5533d73a11715a22}        # (VO_URL and VO_SHA: another package, for a rehearsal)
mkdir -p "$1"
W=$(cd "$1" && pwd)
PKG=${URL##*/}
[ -f "$W/$PKG" ] || curl -fsSL -m 300 -o "$W/$PKG" "$URL"
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
O=$W/virtualon-mister
rm -rf "$O"
mkdir -p "$O"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
install -m 755 "$HERE/run.sh" "$O/run.sh"
install -m 755 "$HERE/prepare.sh" "$O/prepare.sh"
install -m 644 "$HERE/osd.txt" "$O/osd.txt"
cat "$O/source.txt"

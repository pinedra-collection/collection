#!/bin/bash
# build.sh - The House of the Dead 2 for Pinedra's package: the port's own release, pinned by its SHA-256. Nothing of it is built or carried here.
# The programs hold none of the games' code: they translate the player's own copy while it runs.
#
#     ports/hotd2/build.sh WORKDIR
#
# Out: WORKDIR/hotd2-mister/ with run.sh, prepare.sh, osd.txt, VERSION and source.txt ("URL SHA256 SIZE unpack")
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
URL=${HOTD2_URL-https://github.com/230-v/hotd2-pinedra/releases/download/v1.0/hotd2-pinedra-1.0.tar.gz}
SHA=${HOTD2_SHA-8956af5897e84da08c81888baf6deeacd84acfa83238b699cceade015c1e02c5}        # (HOTD2_URL and HOTD2_SHA: another package, for a rehearsal)
mkdir -p "$1"
W=$(cd "$1" && pwd)
PKG=${URL##*/}
[ -f "$W/$PKG" ] || curl -fsSL -m 300 -o "$W/$PKG" "$URL"
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
O=$W/hotd2-mister
rm -rf "$O"
mkdir -p "$O"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
install -m 755 "$HERE/run.sh" "$O/run.sh"
install -m 755 "$HERE/prepare.sh" "$O/prepare.sh"
install -m 644 "$HERE/osd.txt" "$O/osd.txt"
cat "$O/source.txt"

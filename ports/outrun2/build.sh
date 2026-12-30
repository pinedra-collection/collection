#!/bin/bash
# build.sh - OutRun 2 for Pinedra's package: ArkRetro's engine built for the Pinedra SPEC VR2 core, as the port's
# repository releases it. Nothing of it is built or carried here: the package's outrun2/ names the release's package by
# its address and the SHA-256 pinned below, and Pinedra Collection downloads it from there when a player installs the
# game (pinedra_engine.py install) and unpacks it into pinedra/outrun2/port.
#
#     ports/outrun2/build.sh WORKDIR
#
# Out: WORKDIR/outrun2-mister/ with run.sh, prepare.sh, VERSION and source.txt (a line a package, "URL SHA256 SIZE
# unpack FOLDER"), the pin checked against the release: the package downloaded and its SHA-256 compared. The package
# itself stays in WORKDIR, outside that folder.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O=$W/outrun2-mister
rm -rf "$O"
mkdir -p "$O"
# the folder it goes into, the port's release, the package, its SHA-256
pin() {
    local url=https://github.com/albconde/ORC2CDC/releases/download/$2/$3
    [ -f "$W/$3" ] || curl -fsSL -m 300 -o "$W/$3" "$url"
    echo "$4  $W/$3" | sha256sum -c --quiet
    echo "$url $4 $(wc -c < "$W/$3") unpack $1" >> "$O/source.txt"
}
pin port pinedra-0.1.5 outrun2-mister-0.1.5.tar.gz \
    370577e9797d6811d6411c9f69c4a08d518e22f16fdfd6006f9104e847ab608b
cp "$HERE/VERSION" "$O/VERSION"
install -m 755 "$HERE/run.sh" "$O/run.sh"
install -m 755 "$HERE/prepare.sh" "$O/prepare.sh"
cat "$O/source.txt"

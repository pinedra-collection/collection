#!/bin/bash
# build.sh - Crazy Taxi for Pinedra's package, the arcade game and the Dreamcast game: Pinedra's own ports for the
# Pinedra SPEC VR2 core, as their repositories release them. Nothing of them is built or carried here. Each program
# is the game's own code built for the ARM, which this repository does not hold and its CI could not build without
# the game: the package's crazytaxi/ names the two releases' MiSTer packages by their addresses and the SHA-256
# pinned below, and Pinedra Collection downloads them from there when a player installs the game (pinedra_engine.py
# install) and unpacks them into pinedra/crazytaxi itself, each into a folder of its own. No setup script of a
# port's runs: this folder's run.sh starts the version chosen on the game's page.
#
#     ports/crazytaxi/build.sh WORKDIR
#
# Out: WORKDIR/crazytaxi-mister/ with run.sh, VERSION, preparing.bgra.gz and source.txt (a line a package, "URL SHA256 SIZE unpack
# FOLDER": the word says that the package is unpacked, into that folder of pinedra/crazytaxi), the pins checked
# against the releases: each package downloaded and its SHA-256 compared, as ports/ikaruga fetches its own. The
# packages themselves stay in WORKDIR, outside that folder.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O=$W/crazytaxi-mister
rm -rf "$O"
mkdir -p "$O"
# the folder it goes into, the port's repository, its release, the package, its SHA-256
pin() {
    local url=https://gitlab.com/catallo/$2/-/releases/v$3/downloads/$4
    [ -f "$W/$4" ] || curl -fsSL -m 300 -o "$W/$4" "$url"
    echo "$5  $W/$4" | sha256sum -c --quiet
    echo "$url $5 $(wc -c < "$W/$4") unpack $1" >> "$O/source.txt"
}
pin arcade crazy-taxi-naomi-port 0.1.0 crazytaxi-mister-0.1.0.tar.gz \
    96105ce8d932835f4912dad1a77bf67c4d8929a87b1f84a327f9149dafa4f914
pin dc crazy-taxi-dreamcast-port 0.1.0 crazytaxi-dc-mister-0.1.0.tar.gz \
    0b1641bcab02d612e049d3cec9b120b94072a5773b0e835a0fbe0e7fd952497a
cp "$HERE/VERSION" "$O/VERSION"
install -m 755 "$HERE/run.sh" "$O/run.sh"
install -m 644 "$HERE/preparing.bgra.gz" "$O/preparing.bgra.gz"     # the first start's picture (run.sh)
cat "$O/source.txt"

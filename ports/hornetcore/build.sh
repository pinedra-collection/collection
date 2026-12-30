#!/bin/bash
# build.sh - The Pinedra Hornet core for Pinedra's package, as its repository releases it. The core is not compiled
# here: the release's zip is downloaded by its address, checked, and its core file taken out under the name the
# games' shortcuts load. The folder is one that the core's games share (ports/launcher/shared.txt).
#
#     ports/hornetcore/build.sh WORKDIR
#
# Out: WORKDIR/hornetcore-mister/ with "Pinedra Hornet.rbf", its licences and VERSION, for
# /media/fat/pinedra/hornetcore/ on the MiSTer.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
TAG=beta-20261230-2
ZIP=Pinedra_Hornet_beta_20261230_2.zip
SHA=401fa8db1d138e82facd1e263991ddae54fcf7b7a8301c10d3e7b87fbe8c4f69
RBF=Pinedra_Hornet_20261230_2.rbf
URL=https://github.com/pinedra-collection/pinedra-gpu-hornet/releases/download/$TAG/$ZIP
[ -f "$W/$ZIP" ] || curl -fsSL -m 300 -o "$W/$ZIP" "$URL"
echo "$SHA  $W/$ZIP" | sha256sum -c --quiet
O=$W/hornetcore-mister
rm -rf "$O"
mkdir -p "$O"
unzip -p "$W/$ZIP" "$RBF" > "$O/Pinedra Hornet.rbf"
[ -s "$O/Pinedra Hornet.rbf" ] || { echo "$ZIP holds no $RBF"; exit 1; }
unzip -p "$W/$ZIP" COPYING > "$O/COPYING"
unzip -p "$W/$ZIP" rtl/pinedra/COPYING.LESSER > "$O/COPYING.LESSER"
unzip -p "$W/$ZIP" NOTICE.md > "$O/NOTICE.md"
cp "$HERE/VERSION" "$O/"
ls -l "$O"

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
TAG=beta-20261230-4
ZIP=Pinedra_Hornet_beta_20261230_4.zip
SHA=c1b623c2749101d8b03fcb084c5115363d404fcb06bf3e44896650cadcae39fa
RBF=Pinedra_Hornet_20261230_4.rbf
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

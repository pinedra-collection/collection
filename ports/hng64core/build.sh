#!/bin/bash
# build.sh - The Pinedra HyperNG64 core for Pinedra's package, as its repository releases it. The core is not compiled
# here: the release's zip is downloaded by its address, checked, and its core file taken out under the name the
# games' shortcuts load. The folder is one that the core's games share (ports/launcher/shared.txt).
#
#     ports/hng64core/build.sh WORKDIR
#
# Out: WORKDIR/hng64core-mister/ with "Pinedra HyperNG64.rbf", its licences and VERSION, for
# /media/fat/pinedra/hng64core/ on the MiSTer.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
TAG=beta-20261230c
ZIP=Pinedra_HyperNG64_beta_20261230c.zip
SHA=9aaafbe52f95cb96707bd700feeeac682b478e72a5ee129de991a9a17681dc1e
RBF=Pinedra_HyperNG64_20261230c.rbf
URL=https://github.com/pinedra-collection/pinedra-gpu-hng64/releases/download/$TAG/$ZIP
[ -f "$W/$ZIP" ] || curl -fsSL -m 300 -o "$W/$ZIP" "$URL"
echo "$SHA  $W/$ZIP" | sha256sum -c --quiet
O=$W/hng64core-mister
rm -rf "$O"
mkdir -p "$O"
unzip -p "$W/$ZIP" "$RBF" > "$O/Pinedra HyperNG64.rbf"
[ -s "$O/Pinedra HyperNG64.rbf" ] || { echo "$ZIP holds no $RBF"; exit 1; }
for f in LICENSE COPYING.LESSER LICENSE.CERN-OHL-W-2.0 NOTICE.md; do unzip -p "$W/$ZIP" $f > "$O/$f"; done
cp "$HERE/VERSION" "$O/"
ls -l "$O"

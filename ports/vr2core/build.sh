#!/bin/bash
# build.sh - The Pinedra SPEC VR2 core for Pinedra's package, as its repository releases it: the core that takes
# the command words of the Dreamcast's and NAOMI's graphics chip, for the games of those machines whose own program
# runs on the ARM (ports/crazytaxi). Nothing is compiled here: the release's zip is downloaded
# from the core's repository by its address and the SHA-256 pinned below, and its core file taken out under the name
# the games' shortcuts load, "Pinedra SPEC VR2.rbf". The folder is one that those games share
# (ports/launcher/shared.txt), so the core reaches a player with the first of them and not before.
#
#     ports/vr2core/build.sh WORKDIR
#
# With it the core's adjust program, adjust.sh and adjust.py, two files of the same repository at a tag of their own:
# Pinedra Collection's Settings start it on this core to set the width of its picture on a CRT.
#
# Out: WORKDIR/vr2core-mister/ with "Pinedra SPEC VR2.rbf", adjust.sh and adjust.py and nothing else, for
# /media/fat/pinedra/vr2core/ on the MiSTer (the folder named as every title's build folder is).
# VERSION here is the core's own version, which its OSD shows.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
TAG=beta-20261220b                                                          # the release with core 0.2.0, the build with clean timing
ZIP=Pinedra_SPEC_VR2_beta_20261220b.zip
SHA=359e82ea1d27ed9d007d5cb5c8da270facc51ce05206bf05e05495ee89bb80bd      # that zip
RBF=Pinedra_SPEC_VR2_beta_20261220b/Pinedra_SPEC_VR2_20261220b.rbf           # the core file in it
URL=https://github.com/pinedra-collection/pinedra-gpu-spec-vr2/releases/download/$TAG/$ZIP
[ -f "$W/$ZIP" ] || curl -fsSL -m 300 -o "$W/$ZIP" "$URL"
echo "$SHA  $W/$ZIP" | sha256sum -c --quiet
O=$W/vr2core-mister
rm -rf "$O"
mkdir -p "$O"
unzip -p "$W/$ZIP" "$RBF" > "$O/Pinedra SPEC VR2.rbf"
[ -s "$O/Pinedra SPEC VR2.rbf" ] || { echo "$ZIP holds no $RBF"; exit 1; }
# The tool that sets the core's analog picture width by eye (Pinedra Collection's Settings start it with the core
# loaded: ports/launcher/cores.txt, "adjust"): two files of the core's repository at the tag below, each by its
# SHA-256.
TOOLS=adjust-20261220
RAW=https://raw.githubusercontent.com/pinedra-collection/pinedra-gpu-spec-vr2/$TOOLS/tools/vr2
while read -r sha name; do
    [ -f "$W/$TOOLS-$name" ] || curl -fsSL -m 60 -o "$W/$TOOLS-$name" "$RAW/$name"
    echo "$sha  $W/$TOOLS-$name" | sha256sum -c --quiet
    cp "$W/$TOOLS-$name" "$O/$name"
done <<TOOLFILES
250ad0742a01d169596676a21467c4a30184a4a0a3a59cfc466f13201c8d546e  adjust.py
37f070f8f2557d057e0328d0ebea0f5b4bbd2e16ed7cd10ca19731cfb6eb0eeb  adjust.sh
TOOLFILES
chmod 755 "$O/adjust.sh" "$O/adjust.py"
ls -l "$O"

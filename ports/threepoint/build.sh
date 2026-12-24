#!/bin/bash
# Dedicated GPU selected by Collection for Pilotwings 64. The game and
# the driver continue to come from their usual packages.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O="$W/threepoint-mister"
TAG=pw64-three-point-v1.6.3-1
FILE=Pinedra-Three-Point-125MHz.rbf
SHA=e19b06eeb9e48cc0cf4efce82cfaf027858c67d7f45006fb125a17af33b04c12
URL=https://github.com/Turbochop/pinedra-gpu/releases/download/$TAG/$FILE
if [ ! -f "$W/$FILE" ]; then
    curl -fsSL --retry 2 -m 300 -o "$W/$FILE.part" "$URL"
    echo "$SHA  $W/$FILE.part" | sha256sum -c --quiet
    mv "$W/$FILE.part" "$W/$FILE"
fi
echo "$SHA  $W/$FILE" | sha256sum -c --quiet
mkdir -p "$O"
cp "$W/$FILE" "$O/Pinedra Three Point.rbf"
cp "$HERE/VERSION" "$O/"
cp "$HERE/README.md" "$O/SOURCE.txt"

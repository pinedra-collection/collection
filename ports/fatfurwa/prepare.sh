#!/bin/sh
# Fatal Fury - Wild Ambition: what the program reads, made once from the player's ROM set (ports/hng64/prepare.sh)
cd "$(dirname "$0")" || exit 1
exec sh ../hng64/prepare.sh fatfurwa

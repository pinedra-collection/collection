#!/bin/sh
# Thrill Drive: what the program reads, made once from the player's ROM set (ports/hornet/prepare.sh)
cd "$(dirname "$0")" || exit 1
exec sh ../hornet/prepare.sh thrilldgeu

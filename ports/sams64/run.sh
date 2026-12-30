#!/bin/sh
# Samurai Shodown 64 on the HyperNG64 core, started by pinedrad.sh when the core "p_Samurai Shodown 64" loads
cd "$(dirname "$0")" || exit 1
exec sh ../hng64/start.sh sams64

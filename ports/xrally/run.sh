#!/bin/sh
# Xtreme Rally on the HyperNG64 core, started by pinedrad.sh when the core "p_Xtreme Rally" loads
cd "$(dirname "$0")" || exit 1
exec sh ../hng64/start.sh xrally

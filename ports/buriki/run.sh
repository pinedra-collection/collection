#!/bin/sh
# Buriki One on the HyperNG64 core, started by pinedrad.sh when the core "p_Buriki One" loads
cd "$(dirname "$0")" || exit 1
exec sh ../hng64/start.sh buriki

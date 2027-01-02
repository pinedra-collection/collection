#!/bin/sh
# Gradius IV on the Hornet core, started by pinedrad.sh when the core "p_Gradius IV" loads
cd "$(dirname "$0")" || exit 1
exec sh ../hornet/start.sh gradius4

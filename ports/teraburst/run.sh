#!/bin/sh
# Teraburst on the Hornet core, started by pinedrad.sh when the core "p_Teraburst" loads
cd "$(dirname "$0")" || exit 1
exec sh ../hornet/start.sh terabrst

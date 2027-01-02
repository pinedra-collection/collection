#!/bin/sh
# Thrill Drive on the Hornet core, started by pinedrad.sh when the core "p_Thrill Drive" loads
cd "$(dirname "$0")" || exit 1
exec sh ../hornet/start.sh thrilldgeu

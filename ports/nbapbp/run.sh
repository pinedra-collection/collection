#!/bin/sh
# NBA Play By Play on the Hornet core, started by pinedrad.sh when the core "p_NBA Play By Play" loads
cd "$(dirname "$0")" || exit 1
exec sh ../hornet/start.sh nbapbp

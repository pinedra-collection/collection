#!/bin/bash
# celeste/run_test.sh - the host check of how run.sh ends: the game writes an error that ends it to errorLog.txt and
# leaves with status 0 most of the time, and the error screen needs another status and the error as the log's last
# line. With a stand-in for Mono that writes such files. Then the bug report's copy of that file (bugreport.sh).
# Status 0 when every end is as meant.
cd "$(dirname "$0")/.." || exit 1
T=$(mktemp -d "${TMPDIR:-/tmp}/celrun.XXXXXX")
trap 'rm -rf "$T"' EXIT
T=$(cd "$T" && pwd)                     # (without a TMPDIR's double slash: the paths are compared)
bad=0
mkdir -p "$T/pinedra/celeste/bin" "$T/pinedra/es2core/lib" "$T/bin" "$T/games/pinedra/celeste"
cp celeste/run.sh "$T/pinedra/celeste/"; cp launcher/bugreport.sh "$T/pinedra/"
touch "$T/pinedra/es2core/lib/swrast_dri.so"
D=$T/games/pinedra/celeste L=$D/home/Celeste/errorLog.txt
touch "$D/Celeste.exe" "$D/FNA.dll"
# what the test's machine may not have, or would do to itself
printf '#!/bin/bash\nshift 4; exec "$@"\n' > "$T/bin/ionice"
printf '#!/bin/bash\nshift 2; exec "$@"\n' > "$T/bin/nice"
for x in taskset pidof; do printf '#!/bin/bash\nexit 1\n' > "$T/bin/$x"; done
# (stat -c, where stat is not GNU's: the file's size is enough here)
stat -c %s "$0" > /dev/null 2>&1 || printf '#!/bin/bash\n[ -f "$3" ] && wc -c < "$3"\n' > "$T/bin/stat"
cat > "$T/pinedra/celeste/bin/mono-sgen" << 'M'
#!/bin/bash
# the game: writes the entry $ENTRY (the newest first, as Monocle's ErrorLog), ends with $ENDS
L=$XDG_DATA_HOME/Celeste/errorLog.txt
if [ -n "$ENTRY" ]; then
    old=$(sed 1,2d "$L" 2> /dev/null)
    { printf 'Celeste Error Log\n==========================================\n\n'; printf '%b\n' "$ENTRY"; printf '%s\n' "$old"; } > "$L.new"
    mv "$L.new" "$L"
fi
echo "PndCeleste: the agent's last line"
exit "${ENDS:-0}"
M
chmod +x "$T/bin/"* "$T/pinedra/celeste/bin/mono-sgen"
# ends NAME STATUS LAST ENTRY [ENDS]: run.sh's status, and the log's last line
ends() {
    ENTRY=$4 ENDS=${5:-0} PATH="$T/bin:$PATH" CEL_DATA=$D bash "$T/pinedra/celeste/run.sh" > "$T/log" 2>&1
    local s=$? last
    last=$(tail -n 1 "$T/log")
    if [ $s = "$2" ] && [ "$last" = "$3" ]; then echo "$1: $s, $last"; else echo "FAILED: $1: $s, $last"; bad=1; fi
}
agent="PndCeleste: the agent's last line"
start='12/31/2026 10:00:00\nSystem.Exception: No supported FNA3D driver found!\n  at Monocle.Engine..ctor () [0x0000b] in <d7>:0 \n  at Celeste.Celeste.Main (System.String[] args) [0x0012a] in <d7>:0 '
crash='Ver 1.4.0.0\n12/31/2026 10:01:00\nSystem.NullReferenceException: Object reference not set\n  at Celeste.Player.Update () [0x0000b] in <d7>:0 \n  at Monocle.Engine.RunWithLogging () [0x00000] in <d7>:0 '
save='Ver 1.4.0.0\n12/31/2026 10:02:00\nSystem.InvalidOperationException: There is an error in XML document (0, 0). ---> System.Xml.XmlException: Root element is missing.\n  at System.Xml.XmlTextReaderImpl.Throw (System.Exception e) [0x00000] in <a1>:0 \n   --- End of inner exception stack trace ---\n  at Celeste.UserIO.Deserialize[T] (System.IO.Stream stream) [0x00000] in <d7>:0 \n  at Celeste.UserIO.Load[T] (System.String path, System.Boolean backup) [0x0001f] in <d7>:0 '
savestart='12/31/2026 10:03:00\nSystem.IO.IOException: Disk full\n  at Celeste.UserIO.Open (Celeste.UserIO+Mode mode) [0x00000] in <d7>:0 \n  at Celeste.Celeste.Main (System.String[] args) [0x0012a] in <d7>:0 '
ends "left, no error log" 0 "$agent" ""
ends "a start that failed" 1 "System.Exception: No supported FNA3D driver found!" "$start"
ends "left, an old error in the log" 0 "$agent" ""
ends "a crash" 1 "System.NullReferenceException: Object reference not set" "$crash"
ends "left after a save that failed" 0 "$agent" "$save"
ends "a start that failed in the saves" 1 "System.IO.IOException: Disk full" "$savestart"
ends "the game's own status" 75 "$agent" "$start" 75

# the bug report has the log, from the game's folder and from another place (paths.cfg)
report() {                      # report NAME PATH
    rm -rf "$T/pinedra/bugreports"
    PATH="$T/bin:$PATH" bash "$T/pinedra/bugreport.sh" > /dev/null 2>&1
    if grep -qF "== $2" "$T"/pinedra/bugreports/*.txt && grep -q "IOException: Disk full" "$T"/pinedra/bugreports/*.txt; then echo "$1: there"
    else echo "FAILED: $1: not in the bug report"; bad=1; fi
}
report "the error log" "$L"
mkdir -p "$T/pinedra/settings" "$T/else"; mv "$D" "$T/else/celeste"
echo "data.celeste=$T/else/celeste" > "$T/pinedra/settings/paths.cfg"
report "the error log of a moved game" "$T/else/celeste/home/Celeste/errorLog.txt"
exit $bad

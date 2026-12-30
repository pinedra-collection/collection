#!/bin/sh
# main.sh: the port's MiSTer main program (port/MiSTer_VIRTUAFIGHTER4), which adds the game's options to the OSD, put
# on the card, and its section in MiSTer.ini: [p_Virtua Fighter 4 FT] with main=MiSTer_VIRTUAFIGHTER4. The section is
# added only when the player said yes to it (PND_INI_YES=1, from Pinedra Collection's question), once, after a dated
# copy of MiSTer.ini. The game runs without either: then its OSD has the core's own lines alone.
#   main.sh --remove    takes the section and the program away
cd "$(dirname "$0")" || exit 1
FAT=${PND_FAT:-/media/fat}
INI=$FAT/MiSTer.ini MAIN=MiSTer_VIRTUAFIGHTER4 SECTION='[p_Virtua Fighter 4 FT]'
has() { tr -d '\r' < "$INI" 2> /dev/null | sed 's/[ 	]*$//' | grep -qxF "$SECTION"; }
keep() { [ ! -f "$INI" ] || cp -p "$INI" "$INI.virtuafighter4-$(date +%Y%m%d-%H%M%S)"; }

if [ "$1" = --remove ]; then
    if has; then
        keep && awk -v s="$SECTION" '/^\[/ { h = $0; sub(/[ \t\r]+$/, "", h); skip = h == s } !skip' "$INI" > "$INI.new" &&
            cat "$INI.new" > "$INI" && rm -f "$INI.new" || exit 1
    fi
    rm -f "$FAT/$MAIN" "$FAT/$MAIN.old"
    exit 0
fi

[ -f "port/$MAIN" ] || exit 0
has || [ "$PND_INI_YES" = 1 ] || exit 0
# An update's program comes at the game's start, when the one before runs: MiSTer leaves a game by starting its own file
# again, by its name, and restarts the whole device when that is gone. So that one is renamed, not replaced, and goes at
# the next start.
if ! cmp -s "port/$MAIN" "$FAT/$MAIN"; then
    cp "port/$MAIN" "$FAT/$MAIN.new" && chmod 755 "$FAT/$MAIN.new" &&
        { [ ! -f "$FAT/$MAIN" ] || mv -f "$FAT/$MAIN" "$FAT/$MAIN.old"; } && mv -f "$FAT/$MAIN.new" "$FAT/$MAIN" ||
        { [ -f "$FAT/$MAIN" ] || mv -f "$FAT/$MAIN.old" "$FAT/$MAIN" 2> /dev/null
          echo "$MAIN could not be written to $FAT"; exit 1; }
else
    rm -f "$FAT/$MAIN.old"
fi
if ! has; then
    keep || { echo "MiSTer.ini could not be copied"; exit 1; }
    if [ -s "$INI" ] && [ -n "$(tail -c 1 "$INI")" ]; then echo >> "$INI"; fi
    printf '\n%s\nmain=%s\n' "$SECTION" "$MAIN" >> "$INI" || { echo "MiSTer.ini could not be written"; exit 1; }
fi

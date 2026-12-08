#!/bin/bash
# addons_test.sh - the host check of the add-ons (Pinedra Collection 0.19.0, addons.h): which entries
# of addons/ the Add-on row offers each game (made-up WADs: maps in Doom's, Hexen's and UDMF's
# format, none, an IWAD, a broken file, the 2024 edition's files PrBoom+ does not play; folders;
# patches beside a WAD and alone), the value settings.sh hands on, and the arguments the Doom
# port's and the Hexen port's run.sh give their engines (stand-ins that print them). With
# ADDON_WADS=DIR also the 2024 edition's add-ons there (nerve.wad, masterlevels.wad, sigil.wad,
# sigil2.wad: GOG's DOOM + DOOM II) as each game sees them. Status 0 when all is as meant.
cd "$(dirname "$0")/.." || exit 1
REPO=$(cd ../.. && pwd)
T=$(mktemp -d "${TMPDIR:-/tmp}/addons.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -Wall -o "$T/addontest" tests/addontest.c || { echo "addons_test: addontest does not build"; exit 1; }
bad=0
ok() { echo "ok: $1"; }
no() { echo "FAILED: $1"; bad=1; }
# mkwad FILE KIND LUMP...: a WAD (KIND PWAD or IWAD) of empty lumps of these names
mkwad() {
    python3 - "$@" <<'EOF'
import struct, sys
f, kind, names = sys.argv[1], sys.argv[2], sys.argv[3:]
d = b"".join(struct.pack("<ii8s", 12, 0, n.encode()) for n in names)
open(f, "wb").write(kind.encode() + struct.pack("<ii", len(names), 12) + d)
EOF
}
M="THINGS LINEDEFS SIDEDEFS VERTEXES SEGS SSECTORS NODES SECTORS REJECT BLOCKMAP"
A=$T/addons
mkdir -p "$A/My Pack" "$A/Bad Pack" "$A/Empty" "$A/Patches"
mkwad "$A/ep.wad" PWAD E1M1 $M E1M2 $M
mkwad "$A/maps.wad" PWAD MAP01 $M MAP02 $M
mkwad "$A/hexmaps.wad" PWAD MAP01 $M BEHAVIOR MAP02 $M BEHAVIOR SCRIPTS
mkwad "$A/udmf.wad" PWAD MAP01 TEXTMAP ZNODES ENDMAP
mkwad "$A/sprites.wad" PWAD S_START TROOA1 S_END DEHACKED
mkwad "$A/game.wad" IWAD MAP01 $M
printf 'not a wad' > "$A/broken.wad"
mkwad "$A/av.wad" PWAD MAP01 $M
printf 'Patch File for DeHackEd v3.0\n' > "$A/AV.DEH"
printf 'Patch File for DeHackEd v3.0\n' > "$A/fix.deh"
mkwad "$A/My Pack/a.wad" PWAD MAP01 $M
mkwad "$A/My Pack/b.wad" PWAD D_RUNNIN
printf 'Patch File for DeHackEd v3.0\n' > "$A/My Pack/x.bex"
mkwad "$A/Bad Pack/a.wad" PWAD MAP01 $M
mkwad "$A/Bad Pack/doom2.wad" IWAD MAP01 $M
printf 'Patch File for DeHackEd v3.0\n' > "$A/Patches/p.deh"
mkwad "$A/id1.wad" PWAD MAP01 $M
mkwad "$A/NERVE.WAD" PWAD MAP01 $M
mkwad "$A/._av.wad" PWAD MAP01 $M
mkwad "$A/A very long name of a map pack that goes on and on.wad" PWAD MAP01 $M
printf 'read me\n' > "$A/readme.txt"

# the classes (AM_DOOM_E 1, AM_DOOM_M 2, AM_HEXEN_M 4, AM_OTHER 8, AM_IWAD 16, AM_BAD 32)
got=$(cd "$A" && "$T/addontest" -c ep.wad maps.wad hexmaps.wad udmf.wad sprites.wad game.wad broken.wad | tr '\n' ' ')
want="ep.wad 1 maps.wad 2 hexmaps.wad 4 udmf.wad 8 sprites.wad 0 game.wad 18 broken.wad 32 "
[ "$got" = "$want" ] && ok "classes: $got" || no "classes: $got, not $want"

# list GAME WANT DEH EXPECTED (names, '|' between)
list() {
    local got
    got=$("$T/addontest" "$A" "$2" "$3" | cut -d'|' -f1 | paste -sd'|')
    [ "$got" = "$4" ] && ok "$1: $got" || no "$1: $got, not $4"
}
L="A very long name of a map pack that goes on and on.wad"
list doom 1 1 "ep.wad|fix.deh|Patches|sprites.wad"
list doom2 2 1 "$L|av.wad|fix.deh|maps.wad|My Pack|NERVE.WAD|Patches|sprites.wad"
list heretic 1 0 "ep.wad|sprites.wad"
list hexen 4 0 "hexmaps.wad|sprites.wad"
got=$("$T/addontest" "$A" 2 1 | grep -e '^NERVE.WAD|' -e '^A very' | cut -d'|' -f2 | paste -sd'|')
want="A very long name of a map pack that...|No Rest for the Living"
[ "$got" = "$want" ] && ok "labels: $got" || no "labels: $got, not $want"

# the 2024 edition's add-ons (if given)
if [ -n "${ADDON_WADS:-}" ]; then
    mkdir "$T/rr"
    for f in nerve.wad masterlevels.wad sigil.wad sigil2.wad id1.wad; do
        [ -f "$ADDON_WADS/$f" ] && ln -s "$ADDON_WADS/$f" "$T/rr/$f"
    done
    got=$("$T/addontest" "$T/rr" 1 1 | paste -sd' '); [ "$got" = "sigil.wad|Sigil sigil2.wad|Sigil II" ] \
        && ok "Doom, 2024 add-ons: $got" || no "Doom, 2024 add-ons: $got"
    got=$("$T/addontest" "$T/rr" 2 1 | paste -sd' '); [ "$got" = "masterlevels.wad|Master Levels nerve.wad|No Rest for the Living" ] \
        && ok "Doom II, 2024 add-ons: $got" || no "Doom II, 2024 add-ons: $got"
fi

# Install (install.c): the 2024 edition's add-ons go with Doom's and Doom II's files into addons/,
# Legacy of Rust's and the KEX engine's extras do not (an installed DOOM + DOOM II folder copied in)
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread || { echo "addons_test: insttest does not build"; exit 1; }
G="$T/inst/install/DOOM + DOOM II"
mkdir -p "$G/dosdoom/base" "$T/inst/doom" "$T/tools"
for f in doom.wad doom2.wad plutonia.wad tnt.wad nerve.wad masterlevels.wad sigil.wad sigil2.wad id1.wad id24res.wad \
         extras.wad; do echo x > "$G/$f"; done
for f in DOOM.WAD DOOM2.WAD ATTACK.WAD; do echo x > "$G/dosdoom/base/$f"; done
inst() {   # GAME EXPECTED (the destinations, '|' between)
    local o got
    o=$("$T/insttest" "$T/inst" "$1" doom "$T/tools" 2>&1)
    got=$(printf '%s\n' "$o" | sed -n 's/.* -> //p' | LC_ALL=C sort | paste -sd'|')
    case "$o" in "plan: "*"complete 1,"*) ;; *) no "Install $1: $(printf '%s' "$o" | head -1)"; return ;; esac
    [ "$got" = "$2" ] && ok "Install $1: $got" || no "Install $1: $got, not $2"
}
inst doom "/doom/addons/sigil.wad|/doom/addons/sigil2.wad|/doom/doom.wad"
inst doom2 "/doom/addons/masterlevels.wad|/doom/addons/nerve.wad|/doom/doom2/doom2.wad"
inst plutonia "/doom/plutonia/plutonia.wad"
# the games installed before 0.19.0 (their files in place), the package's folder copied in again:
# the add-ons alone, which Collection's Add-ons row installs; one there already stays out
mkdir -p "$T/inst/doom/doom2" "$T/inst/doom/plutonia" "$T/inst/doom/tnt" "$T/inst/doom/addons"
for f in doom.wad doom2/doom2.wad plutonia/plutonia.wad tnt/tnt.wad addons/sigil2.wad; do echo x > "$T/inst/doom/$f"; done
inst doom "/doom/addons/sigil.wad"
inst doom2 "/doom/addons/masterlevels.wad|/doom/addons/nerve.wad"
o=$("$T/insttest" "$T/inst" tnt doom "$T/tools" 2>&1 | head -1)
case "$o" in "plan: 0 files, "*"complete 1,"*) ok "Install tnt, installed: nothing" ;; *) no "Install tnt, installed: $o" ;; esac
# GOG's setup file of DOOM + DOOM II (its WADs as the package lists them, tests/doom-gog-setup.list,
# printed by a stand-in for innoextract): for a new install, and copied in again after one
printf '#!/bin/sh\ncase " $* " in *" -l "*) cat "%s";; *) exit 1;; esac\n' "$PWD/tests/doom-gog-setup.list" > "$T/tools/innoextract"
chmod +x "$T/tools/innoextract"
mkdir -p "$T/setup/install" "$T/setup/doom"
echo x > "$T/setup/install/setup_doom_+_doom_ii_test.exe"
insts() {  # GAME EXPECTED (the files' sources, '|' between)
    local o got
    o=$("$T/insttest" "$T/setup" "$1" doom "$T/tools" 2>&1)
    got=$(printf '%s\n' "$o" | sed -n 's/^  \(.*\) -> .*/\1/p' | sed 's/.*contents\///' | LC_ALL=C sort | paste -sd'|')
    case "$o" in "plan: "*"complete 1,"*) ;; *) no "Install $1 from the setup file: $(printf '%s' "$o" | head -1)"; return ;; esac
    [ "$got" = "$2" ] && ok "Install $1 from the setup file: $got" || no "Install $1 from the setup file: $got, not $2"
}
insts doom "doom.wad|sigil.wad|sigil2.wad"
insts doom2 "doom2.wad|masterlevels.wad|nerve.wad"
mkdir -p "$T/setup/doom/doom2"; echo x > "$T/setup/doom/doom.wad"; echo x > "$T/setup/doom/doom2/doom2.wad"
insts doom "sigil.wad|sigil2.wad"
insts doom2 "masterlevels.wad|nerve.wad"

# settings.sh: addon= as pnd_addon (its paths moved below $T)
mkdir -p "$T/pinedra/settings"
sed "s#/media/fat/pinedra#$T/pinedra#g" "$REPO/ports/launcher/settings.sh" > "$T/settings.sh"
sv() {     # GAME LINE: pnd_addon after the line in GAME's file
    printf '%s\n' "$2" > "$T/pinedra/settings/$1.cfg"
    (cd "$T" && . ./settings.sh "$1" 2> /dev/null; printf '%s' "$pnd_addon")
}
[ "$(sv doom2 'addon=My Pack')" = "My Pack" ] && ok "settings.sh: a folder's name" || no "settings.sh: addon=My Pack"
[ "$(sv doom2 "$(printf 'addon=av.wad\r')")" = "av.wad" ] && ok "settings.sh: a Windows line end" || no "settings.sh: CR"
[ -z "$(sv doom2 'addon=../x.wad')" ] && ok "settings.sh: a name with a slash not taken" || no "settings.sh: slash"
[ -z "$(sv bench 'addon=av.wad')" ] && ok "settings.sh: none for the benchmarks" || no "settings.sh: bench"
[ -z "$(sv doom 'fps=1')" ] && ok "settings.sh: no line, no add-on" || no "settings.sh: none"

# the start scripts, with stand-in engines that print their arguments, [one] [each]
if [ -e /media/fat/pinedra/settings.sh ]; then
    echo "addons_test: /media/fat/pinedra/settings.sh is here (a MiSTer?): the start scripts not tried"
else
    P=$T/pkg
    mkdir -p "$P/doom/doom2" "$P/doom/shareware" "$P/hexen/deathkings" "$P/hexen/heretic/shareware"
    cp "$REPO/ports/doom/run.sh" "$P/doom/"
    cp "$REPO/ports/hexen/run.sh" "$REPO/ports/hexen/deathkings.sh" "$REPO/ports/hexen/heretic.sh" "$P/hexen/"
    for e in doom/prboom-plus hexen/dsda-doom; do
        printf '#!/bin/sh\nfor a; do printf "[%%s]" "$a"; done; echo\n' > "$P/$e"
        chmod +x "$P/$e"
    done
    : > "$P/doom/doom.wad"; : > "$P/doom/doom2/doom2.wad"; : > "$P/doom/shareware/doom1.wad"
    : > "$P/hexen/hexen.wad"; : > "$P/hexen/deathkings/hexdd.wad"; : > "$P/hexen/heretic/shareware/heretic1.wad"
    cp -r "$A" "$P/doom/addons"
    mkdir "$P/hexen/addons"; mkwad "$P/hexen/addons/hx.wad" PWAD MAP01 $M BEHAVIOR
    # run DIR SCRIPT [VAR=VALUE...] -- ARGS: the engine's arguments
    run() {
        local d=$1 s=$2
        shift 2
        local env=()
        while [ "$1" != -- ]; do env+=("$1"); shift; done
        shift
        (cd "$P/$d" && env -u pnd_addon "${env[@]}" sh "./$s" "$@" 2>&1) | tail -n 1
    }
    # has NAME LINE PART...: each part in the line
    has() {
        local n=$1 l=$2
        shift 2
        for p; do case $l in *"$p"*) ;; *) no "$n: no $p in $l"; return ;; esac; done
        ok "$n"
    }
    hasnt() { case $2 in *"$3"*) no "$1: $3 in $2" ;; *) ok "$1" ;; esac; }
    l=$(run doom run.sh PND_GAME=doom2 PND_IWAD=doom2/doom2.wad PND_ADDON=NERVE.WAD -- -warp 1)
    has "Doom II with a WAD" "$l" "[-iwad][doom2/doom2.wad]" "[-warp][1][-file][addons/NERVE.WAD]" \
        "[-save][$P/doom/home/save-doom2-addons/NERVE]"
    hasnt "Doom II with a WAD: no patch" "$l" "[-deh]"
    l=$(run doom run.sh PND_GAME=doom2 PND_IWAD=doom2/doom2.wad PND_ADDON=av.wad --)
    has "a WAD and its patch" "$l" "[-file][addons/av.wad][-deh][addons/AV.DEH]"
    l=$(run doom run.sh PND_GAME=doom2 PND_IWAD=doom2/doom2.wad "PND_ADDON=My Pack" --)
    has "a folder" "$l" "[-file][addons/My Pack/a.wad][addons/My Pack/b.wad][-deh][addons/My Pack/x.bex]" \
        "[-save][$P/doom/home/save-doom2-addons/My Pack]"
    [ -d "$P/doom/home/save-doom2-addons/My Pack" ] && ok "the folder's saves' folder made" || no "no saves' folder"
    l=$(run doom run.sh PND_ADDON=Patches --)
    has "a folder of patches alone" "$l" "[-deh][addons/Patches/p.deh]"
    hasnt "a folder of patches alone: no -file" "$l" "[-file]"
    l=$(run doom run.sh PND_ADDON=fix.deh --)
    has "a patch alone" "$l" "[-iwad][doom.wad]" "[-deh][addons/fix.deh]" "[-save][$P/doom/home/save-doom-addons/fix]"
    rm "$P/doom/doom.wad"
    l=$(run doom run.sh PND_ADDON=ep.wad --)
    has "the shareware episode" "$l" "[-iwad][shareware/doom1.wad]" "[-save][$P/doom/home/save-doom]"
    hasnt "the shareware episode: no add-on" "$l" "[-file]"
    : > "$P/doom/doom.wad"
    l=$(run doom run.sh PND_ADDON=gone.wad --)
    has "an add-on not there" "$l" "[-save][$P/doom/home/save-doom]"
    hasnt "an add-on not there: no -file" "$l" "[-file]"
    l=$(run doom run.sh PND_ADDON=../doom.wad --)
    hasnt "a name with a slash" "$l" "[-file]"
    l=$(run doom run.sh --)
    has "no add-on" "$l" "[-save][$P/doom/home/save-doom]"
    hasnt "no add-on: no -file" "$l" "[-file]"
    l=$(run hexen deathkings.sh PND_ADDON=hx.wad --)
    has "Deathkings with an add-on: one -file" "$l" "[-file][deathkings/hexdd.wad][addons/hx.wad]" \
        "[-save][$P/hexen/home/save-deathkings-addons/hx]"
    l=$(run hexen deathkings.sh --)
    has "Deathkings alone" "$l" "[-file][deathkings/hexdd.wad]" "[-save][$P/hexen/home/save-deathkings]"
    l=$(run hexen run.sh PND_ADDON=hx.wad --)
    has "Hexen with an add-on" "$l" "[-iwad][hexen.wad]" "[-file][addons/hx.wad]"
    l=$(run hexen heretic.sh PND_ADDON=hx.wad --)
    has "Heretic's shareware episode" "$l" "[-iwad][heretic/shareware/heretic1.wad]"
    hasnt "Heretic's shareware episode: no add-on" "$l" "[-file]"
fi
[ $bad = 0 ] && echo "addons_test: ok"
exit $bad

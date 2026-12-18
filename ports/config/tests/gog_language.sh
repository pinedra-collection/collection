#!/bin/bash
# gog_language.sh - the host check of the language Config asks innoextract for (install.c). A GOG setup
# file can hold a file once for each of its languages, and without a language innoextract takes one of
# them by its own rule. Both of Config's calls, the listing and the unpacking, must name the default
# language. A stand-in for innoextract notes its arguments, prints the real listing of GOG's Heretic +
# Hexen setup file (tests/hh-gog-setup.list) and unpacks nothing. Status 0 when both calls name it.
cd "$(dirname "$0")/.." || exit 1
T=$(mktemp -d "${TMPDIR:-/tmp}/goglang.XXXXXX")
trap 'rm -rf "$T"' EXIT
${CC:-cc} -O1 -w -o "$T/insttest" tests/insttest.c tr1psx.c -lpthread || { echo "gog_language: insttest does not build"; exit 1; }
mkdir -p "$T/tools" "$T/r/install" "$T/r/hexen"
cat > "$T/tools/innoextract" << EOF2
#!/bin/sh
echo " \$* " >> "$T/calls"
case " \$* " in *" -l "*) cat "$PWD/tests/hh-gog-setup.list";; *) exit 1;; esac
EOF2
chmod +x "$T/tools/innoextract"
echo x > "$T/r/install/setup_heretic_plus_hexen_4790-v2_(64bit)_(86300).exe"
"$T/insttest" "$T/r" hexen hexen "$T/tools" install > "$T/out" 2>&1
bad=0
grep -e ' -l ' "$T/calls" | grep -q -e '--default-language en-US' \
    || { echo "FAILED: the listing does not name the language: $(grep -e ' -l ' "$T/calls" | head -1)"; bad=1; }
grep -v -e ' -l ' "$T/calls" | grep -q -e '--default-language en-US' \
    || { echo "FAILED: the unpacking does not name the language: $(grep -v -e ' -l ' "$T/calls" | head -1)"; bad=1; }
[ $bad = 0 ] && echo "the listing and the unpacking name the language (en-US)"
exit $bad

#!/bin/bash
# proxy.sh - the daemon's proxy_env (ports/launcher/pinedrad.sh): the proxy it finds for the downloads, and what it
# writes into the log. The functions are taken out of the daemon's file. Status 0 when every case is as expected.
set -u
D=$(cd "$(dirname "$0")/../../launcher" && pwd)
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
for f in proxy_of proxy_env; do
    eval "$(sed -n "/^$f() {/,/^}\$/p" "$D/pinedrad.sh")"
    declare -F $f > /dev/null || { echo "$f: not found in pinedrad.sh"; exit 1; }
done
ETC=$T/etc FAT=$T/fat fail=0
unset http_proxy https_proxy no_proxy HTTP_PROXY HTTPS_PROXY NO_PROXY all_proxy ALL_PROXY
log() { echo "$*" >> "$T/log"; }
fresh() { rm -rf "$ETC" "$FAT" "$T/log"; mkdir -p "$ETC/profile.d" "$FAT"; : > "$T/log"; }
# try TEXT EXPECTED ("http https no", as a program started here sees them)
try() {
    local got
    got=$(proxy_env; sh -c 'echo "${http_proxy:--} ${https_proxy:--} ${no_proxy:--}"')
    if [ "$got" = "$2" ]; then echo "ok    $1"; else echo "FAIL  $1: $got, expected $2"; fail=1; fi
}
L=localhost,127.0.0.1 P=http://192.168.1.5:7890
fresh; try "nothing set" "- - -"
[ ! -s "$T/log" ] || { echo "FAIL  a line in the log without a proxy"; fail=1; }
printf '[MiSTer]\nhttp_proxy = %s\n' "$P" > "$FAT/downloader.ini"; try "downloader.ini" "$P $P $L"
printf "[MiSTer]\r\nhttp_proxy = '%s'\r\n" "$P" > "$FAT/downloader.ini"; try "in quotes, saved on Windows" "$P $P $L"
printf "[MiSTer]\nhttp_proxy = ''\n; http_proxy = $P\n" > "$FAT/downloader.ini"; try "empty and commented out" "- - -"
fresh; echo "export http_proxy=\"$P\" https_proxy=\"http://b:1\"" > "$ETC/profile"; try "/etc/profile, one line" "$P http://b:1 $L"
printf 'export HTTPS_PROXY=%s; export NO_PROXY=nas\nexport https_proxy=$HTTPS_PROXY\n' "$P" > "$ETC/profile"
try "https alone, capitals, a reference" "- $P nas"
echo "HTTP_PROXY=http://c:2" > "$ETC/environment"; try "/etc/environment first" "http://c:2 http://c:2 $L"
fresh; echo 'http_proxy=$(touch '"$T"'/ran)' > "$ETC/profile"; try "a command is not run" "- - -"
[ ! -e "$T/ran" ] || { echo "FAIL  the command ran"; fail=1; }
fresh; echo "http_proxy = http://me:secret@10.0.0.1:3128/" > "$FAT/downloader.ini"
try "with a password" "http://me:secret@10.0.0.1:3128/ http://me:secret@10.0.0.1:3128/ $L"
grep -q "proxy 10.0.0.1:3128 (" "$T/log" && ! grep -q "secret\|me:" "$T/log" || { echo "FAIL  the log: $(cat "$T/log")"; fail=1; }
export http_proxy=http://env:9; try "the daemon's own environment first" "http://env:9 http://env:9 $L"
exit $fail

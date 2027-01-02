#!/bin/bash
# Test both the real rejection rule and the successful move using a stand-in.
# Then the Neo Kobe set's own files: one by one, and out of the game's two
# archives, which a stand-in for 7zr lists and unpacks.
set -eu
cd "$(dirname "$0")/../config"
t=$(mktemp -d "${TMPDIR:-/tmp}/urusei.XXXXXX")
trap 'rm -rf "$t"' EXIT
name=Urusei-Yatsura-Koi-no-Survival-Birthday_FM-7_JA_Neo-Kobe-Release.zip
mkdir -p "$t/tools" "$t/install/game"
root=$t
src=$t/install/game/$name
dst=$t/urusei/$name
truncate -s 3399199 "$src"
sum=$(sha256sum < "$src" | cut -d' ' -f1)
plan() {
    "$t/test" "$root" urusei urusei "$root/tools" install > "$t/plan"
    grep -q "^plan: $1 files, .*complete $2" "$t/plan" || { cat "$t/plan"; exit 1; }
}
# Whether Collection finds the edition in the game's folder: 1, or 0.
cat > "$t/there.c" <<'END'
#include "install.c"
int main(int argc, char **argv)
{
    unsigned m = 0;
    int n = install_editions("urusei", argv[1], &m);
    printf("%d %u\n", n, m);
    return 0;
}
END
there() {
    [ "$("$t/there" "$root/urusei")" = "1 $1" ] || { echo "the edition: $("$t/there" "$root/urusei"), not 1 $1"; exit 1; }
}
${CC:-cc} -O1 -w -I. -o "$t/there" "$t/there.c" tr1psx.c -lpthread
${CC:-cc} -O1 -w -o "$t/test" tests/insttest.c tr1psx.c -lpthread
plan 0 0
test -f "$src" && test ! -f "$dst" || exit 1
${CC:-cc} -O1 -w -DURUSEI_SHA256="\"$sum\"" -o "$t/test" tests/insttest.c tr1psx.c -lpthread
truncate -s 100 "$src"
plan 0 0
test -f "$src"
truncate -s 3399199 "$src"
there 0
plan 1 1
test ! -e "$src"
echo "$sum  $dst" | sha256sum -c --quiet
there 1
plan 0 0

# The set's files one by one, known by their names and sizes.
base="Urusei Yatsura - Koi no Survival Birthday (FM77AV)"
files() {
    printf '%s\n' "382896 $base (Disk 1).d77" "380848 $base (Disk 2).d77" "380848 $base (Disk 3).d77" \
        "1877514 $base (manual).pdf" "1126628 $base (map).pdf"
}
in_place() {
    files | while read -r size file; do
        [ "$(stat -c %s "$root/urusei/$file")" = "$size" ] || { echo "not in place: $file"; exit 1; }
    done
}
root=$t/loose
mkdir -p "$root/tools" "$root/install/set"
files | while read -r size file; do truncate -s "$size" "$root/install/set/$file"; done
truncate -s 380847 "$root/install/set/$base (Disk 3).d77"
plan 4 0
grep -q "missing '.*(Disk 3).d77'" "$t/plan" || { cat "$t/plan"; exit 1; }
test -f "$root/install/set/$base (Disk 1).d77"
truncate -s 380848 "$root/install/set/$base (Disk 3).d77"
there 0
plan 5 1
grep -q "^state 2" "$t/plan" || { cat "$t/plan"; exit 1; }
in_place
there 1

# The set's two archives as they are. The disks' archive alone is not enough.
root=$t/archives
mkdir -p "$root/tools" "$root/install"
cat > "$root/tools/7zr" <<'END'
#!/bin/bash
base="Urusei Yatsura - Koi no Survival Birthday (FM77AV)"
list() {
    case $1 in
    *"[FD].7z")
        printf '%s\n' "382896 $base (Disk 1).d77" "380848 $base (Disk 2).d77" "380848 $base (Disk 3).d77" \
            "348848 $base (Save disk).d77" ;;
    *"[extras].7z")
        printf '%s\n' "1877514 $base (manual).pdf" "1126628 $base (map).pdf" ;;
    esac
}
if [ "$1" = l ]; then
    list "${@: -1}" | while read -r size file; do printf 'Path = %s\nSize = %s\n\n' "$file" "$size"; done
    exit
fi
out= arch=
names=()
for a in "$@"; do
    case $a in
    -o*) out=${a#-o} ;;
    x | -*) ;;
    *) if [ -z "$arch" ]; then arch=$a; else names+=("$a"); fi ;;
    esac
done
for n in "${names[@]}"; do
    found=
    while read -r size file; do
        if [ "$file" = "$n" ]; then truncate -s "$size" "$out/$n"; found=1; fi
    done < <(list "$arch")
    [ -n "$found" ] || exit 2
done
END
chmod +x "$root/tools/7zr"
fd="$root/install/$base [FD].7z"
extras="$root/install/$base [extras].7z"
echo archive > "$fd"
plan 3 0
grep -q "missing '.*(manual).pdf, .*(map).pdf'" "$t/plan" || { cat "$t/plan"; exit 1; }
test -f "$fd"
echo archive > "$extras"
there 0
plan 5 1
grep -q "setups 2" "$t/plan" && grep -q "^state 2" "$t/plan" || { cat "$t/plan"; exit 1; }
in_place
test ! -e "$root/urusei/$base (Save disk).d77"
test ! -e "$fd" && test ! -e "$extras"
there 1
echo "urusei_install: ok"

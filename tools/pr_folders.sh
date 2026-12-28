#!/bin/bash
# pr_folders.sh - whether a pull request may be merged, by the paths it changes and .github/pr-folders.txt:
#
#   - a login's own pull request may change the folders the list gives that login (* for everything), so
#     a contributor can merge those on their own once CI has passed
#   - but not the files its line ! names, in whatever folder: those count as outside (a title's entries, C code
#     and tests, which go into Pinedra Collection itself)
#   - anything else needs the approval of a login with * at the pull request's latest commit (a review
#     runs the check again)
#
#     tools/pr_folders.sh REPO PR AUTHOR HEAD_SHA
#
# .github/workflows/folders.yml runs it from the pull request's base branch: the script and the list as
# they were, not as the pull request changes them. It reads the pull request's paths and reviews through
# GitHub's API (GH_TOKEN, reading is enough) and never checks out or runs the pull request's code. It
# prints what it read, then decides.
set -euo pipefail
[ $# -eq 4 ] || { echo "usage: $0 REPO PR AUTHOR HEAD_SHA" >&2; exit 2; }
repo=$1 pr=$2 author=$3 head=$4
cd "$(dirname "$0")/.."
say() { echo "$*"; [ -z "${GITHUB_STEP_SUMMARY:-}" ] || echo "$*" >> "$GITHUB_STEP_SUMMARY"; }

# a login's folders, one a line, each ending in / (or *); logins compare in lower case, as GitHub's do
folders_of() {
    awk -v a="$(tr '[:upper:]' '[:lower:]' <<< "$1")" \
        '!/^#/ && NF > 1 && tolower($1) == a { for (i = 2; i <= NF; i++) print $i }' .github/pr-folders.txt |
        sed '/^\*$/!s:/*$:/:'
}
everything() { folders_of "$1" | grep -qx '\*'; }
folders=$(folders_of "$author")
# the patterns of the line !, one a line, and whether a path matches one (* takes a / too)
guarded=$(awk '$1 == "!" { for (i = 2; i <= NF; i++) print $i }' .github/pr-folders.txt)
is_guarded() {
    local g
    while IFS= read -r g; do
        # shellcheck disable=SC2053  # a pattern on purpose
        [ -n "$g" ] && [[ $1 == $g ]] && return 0
    done <<< "$guarded"
    return 1
}

# every path the pull request changes, a renamed file's old path too
files=$(gh api --paginate "repos/$repo/pulls/$pr/files" --jq '.[] | .filename, (.previous_filename // empty)')
outside=
if ! everything "$author"; then
    while IFS= read -r f; do
        [ -n "$f" ] || continue
        ok=
        while IFS= read -r d; do
            [ -n "$d" ] && [ "${f#"$d"}" != "$f" ] && { ok=1; break; }
        done <<< "$folders"
        [ -z "$ok" ] || ! is_guarded "$f" || ok=
        [ -n "$ok" ] || outside+="$f"$'\n'
    done <<< "$files"
fi

# the logins with * whose latest review (comments aside, the API lists them oldest first) approves the
# latest commit
declare -A last
while read -r login state commit; do
    last[$login]="$state $commit"
done < <(gh api --paginate "repos/$repo/pulls/$pr/reviews" \
    --jq '.[] | select(.state != "COMMENTED" and .state != "PENDING") | "\(.user.login) \(.state) \(.commit_id)"')
approved=
for login in "${!last[@]}"; do
    read -r state commit <<< "${last[$login]}"
    [ "$state" = APPROVED ] && [ "$commit" = "$head" ] && everything "$login" && approved+="$login "
done

say "Pull request #$pr by $author, latest commit ${head:0:12}"
say "$author's own folders: $(printf '%s' "${folders:-none}" | tr '\n' ' ')"
say "Changes $(grep -c . <<< "$files") paths, $(grep -c . <<< "$outside" || true) of them not $author's to merge alone"
say "Approved at the latest commit by a login with *: ${approved:-no one}"
if [ -z "$outside" ]; then
    say "OK: only what $author may change"
elif [ -n "$approved" ]; then
    say "OK: approved by ${approved% }"
else
    say "Not OK: these paths need the approval of a login with * (.github/pr-folders.txt):"
    printf '%s' "$outside" | sed 's/^/    /' | while IFS= read -r l; do say "$l"; done
    exit 1
fi

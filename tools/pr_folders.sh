#!/bin/bash
# pr_folders.sh - whether a pull request may be merged, by the folders it changes:
#
#   - a maintainer's pull request (the repository's admin or maintain role) may change anything
#   - a contributor named in .github/pr-folders.txt may change the folders named there in their own
#     pull requests, so they can merge those on their own once CI has passed
#   - anything else needs a maintainer's approval of the pull request's latest commit; an approval does
#     not start the check, so re-run it after approving
#
#     tools/pr_folders.sh REPO PR AUTHOR HEAD_SHA
#
# .github/workflows/folders.yml runs it on pull_request_target: the script and the list as the base
# branch holds them, so a pull request cannot change the rule it is checked by. It reads the pull request
# through GitHub's API (GH_TOKEN) and never checks out or runs the pull request's code. It always reads
# everything it could need and prints it, then decides.
set -euo pipefail
[ $# -eq 4 ] || { echo "usage: $0 REPO PR AUTHOR HEAD_SHA" >&2; exit 2; }
repo=$1 pr=$2 author=$3 head=$4
cd "$(dirname "$0")/.."
say() { echo "$*"; [ -z "${GITHUB_STEP_SUMMARY:-}" ] || echo "$*" >> "$GITHUB_STEP_SUMMARY"; }

role() {
    gh api "repos/$repo/collaborators/$1/permission" --jq .role_name 2> /dev/null ||
        { echo "pr_folders: cannot read $1's role on $repo" >&2; exit 1; }
}
is_maintainer() { case $1 in admin | maintain) return 0 ;; esac; return 1; }

# the author's role and own folders (logins compare in lower case, as GitHub's do)
author_role=$(role "$author")
lc() { tr '[:upper:]' '[:lower:]'; }
folders=$(awk -v a="$(lc <<< "$author")" '!/^#/ && NF > 1 && tolower($1) == a { for (i = 2; i <= NF; i++) print $i }' \
    .github/pr-folders.txt | sed 's:/*$:/:')

# every path the pull request changes, a renamed file's old path too
files=$(gh api --paginate "repos/$repo/pulls/$pr/files" --jq '.[] | .filename, (.previous_filename // empty)')
outside=
while IFS= read -r f; do
    [ -n "$f" ] || continue
    ok=
    while IFS= read -r d; do
        [ -n "$d" ] && [ "${f#"$d"}" != "$f" ] && { ok=1; break; }
    done <<< "$folders"
    [ -n "$ok" ] || outside+="$f"$'\n'
done <<< "$files"

# the maintainers whose latest review (comments aside, the API lists them oldest first) approves the
# latest commit
declare -A last
while read -r login state commit; do
    last[$login]="$state $commit"
done < <(gh api --paginate "repos/$repo/pulls/$pr/reviews" \
    --jq '.[] | select(.state != "COMMENTED" and .state != "PENDING") | "\(.user.login) \(.state) \(.commit_id)"')
approved=
for login in "${!last[@]}"; do
    read -r state commit <<< "${last[$login]}"
    [ "$state" = APPROVED ] && [ "$commit" = "$head" ] && is_maintainer "$(role "$login")" && approved+="$login "
done

say "Pull request #$pr by $author ($author_role), latest commit ${head:0:12}"
say "Folders of $author's own: $(echo $folders | sed 's/^$/none/')"
say "Changes $(grep -c . <<< "$files") paths, $(grep -c . <<< "$outside" || true) outside those folders"
say "Approved at the latest commit by a maintainer: ${approved:-no one}"
if is_maintainer "$author_role"; then
    say "OK: a maintainer's pull request"
elif [ -z "$outside" ]; then
    say "OK: only $author's own folders"
elif [ -n "$approved" ]; then
    say "OK: approved by ${approved% }"
else
    say "Not OK: these paths need a maintainer's approval (then re-run this check):"
    printf '%s' "$outside" | sed 's/^/    /' | while IFS= read -r l; do say "$l"; done
    exit 1
fi

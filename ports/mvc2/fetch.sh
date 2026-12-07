# fetch.sh - sourced by ports/mvc2/build.sh, ports/cvs2/build.sh and ports/ikaruga/build.sh (W, NAME, REPO,
# V, SHA set; TAG, the release's tag, when it is not V itself: Ikaruga's v0.2.1): the
# address and the SHA-256 pinned in build.sh checked against his release on GitHub (its API names each
# file's SHA-256 and size: nothing is downloaded, so his downloads count only players' installs), then
# only those go into the package (source.txt: "URL SHA256 SIZE"). Pinedra Collection downloads it from
# his GitHub when a player installs the game
TAG=${TAG:-$V}
PKG=$NAME-mister-$V.tar.gz
URL=https://github.com/$REPO/releases/download/$TAG/$PKG
O=$W/$NAME-mister
rm -rf "$O"
mkdir -p "$O"
# GitHub's API: with a token when there is one (GITHUB_TOKEN; CI has its own), whose limit is far above the
# 60 calls an hour GitHub allows an address without one (shared runners run out of those)
API=(curl -fsSL -H "Accept: application/vnd.github+json")
[ -z "${GITHUB_TOKEN:-}" ] || API+=(-H "Authorization: Bearer $GITHUB_TOKEN")
REL=$("${API[@]}" "https://api.github.com/repos/$REPO/releases/tags/$TAG") ||
    { echo "$PKG: GitHub's API gave no answer for $REPO's release $TAG (its limit without a token? GITHUB_TOKEN=...)"; exit 1; }
read -r DIGEST SIZE < <(printf '%s' "$REL" | python3 -c '
import json, sys
for a in json.load(sys.stdin)["assets"]:
    if a["name"] == sys.argv[1]:
        print(a.get("digest") or "none", a["size"])' "$PKG")
[ "$DIGEST" = "sha256:$SHA" ] || { echo "$PKG: GitHub names ${DIGEST:-no file}, not the SHA-256 this build pins"; exit 1; }
echo "$URL $SHA $SIZE" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
cat "$O/source.txt"

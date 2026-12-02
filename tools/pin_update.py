#!/usr/bin/env python3
"""pin_update.py - The third-party ports' pins (ports/*/upstream) against their authors' latest releases.

    tools/pin_update.py [--update] [PORT...]

For each port (all with an upstream file, or the ones named), one line on stdout: "PORT STATE TAG GATE".
  STATE  current: the pin is the latest release; waiting: the latest release has no file of the expected
         name yet, or GitHub names no SHA-256 for it (its files are still being attached); new: a newer
         release, its file's SHA-256 from GitHub's digest (nothing is downloaded: the authors' download
         counts are the players')
  GATE   for a new release: ok when the setup script Pinedra Collection runs on the MiSTer is the same file
         at the pinned release and the new one, review when it changed (or could not be compared); "-" else
--update writes a new release's pin: VERSION, and build.sh's SHA= line. GITHUB_TOKEN, when set, is sent to
GitHub's API (its limit without one is 60 calls an hour an address). Status 0, 1 on an API error."""
import json
import os
import re
import sys
import urllib.error
import urllib.parse
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def api(path):
    req = urllib.request.Request("https://api.github.com" + path, headers={"Accept": "application/vnd.github+json"})
    if os.environ.get("GITHUB_TOKEN"):
        req.add_header("Authorization", "Bearer " + os.environ["GITHUB_TOKEN"])
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return json.load(r)
    except urllib.error.HTTPError as e:
        if e.code == 404:
            return None
        raise


def upstream(port):
    conf = {}
    for line in open(os.path.join(ROOT, "ports", port, "upstream")):
        line = line.strip()
        if line and not line.startswith("#") and "=" in line:
            k, v = line.split("=", 1)
            conf[k] = v
    return conf


def setup_blob(repo, path, tag):
    r = api("/repos/%s/contents/%s?ref=%s" % (repo, urllib.parse.quote(path), urllib.parse.quote(tag)))
    return r.get("sha") if isinstance(r, dict) else None


def check(port):
    conf = upstream(port)
    pinned = open(os.path.join(ROOT, "ports", port, "VERSION")).read().strip()
    rel = api("/repos/%s/releases/latest" % conf["REPO"])
    if not rel:
        return pinned, "current", pinned, "-", None
    tag = rel["tag_name"]
    if tag == pinned:
        return pinned, "current", tag, "-", None
    name = conf["ASSET"].replace("{V}", tag)
    asset = next((a for a in rel.get("assets", []) if a["name"] == name), None)
    digest = (asset or {}).get("digest") or ""
    if not digest.startswith("sha256:"):
        return pinned, "waiting", tag, "-", None
    old, new = setup_blob(conf["REPO"], conf["SETUP"], pinned), setup_blob(conf["REPO"], conf["SETUP"], tag)
    gate = "ok" if old and new and old == new else "review"
    return pinned, "new", tag, gate, (digest[7:], name)


def write_pin(port, tag, sha, name):
    d = os.path.join(ROOT, "ports", port)
    open(os.path.join(d, "VERSION"), "w").write(tag + "\n")
    p = os.path.join(d, "build.sh")
    s = open(p).read()
    s, n = re.subn(r"(?m)^SHA=[0-9a-f]{64}.*$", "SHA=%s      # %s" % (sha, name), s)
    if n != 1:
        sys.exit("%s: no single SHA= line" % p)
    open(p, "w").write(s)


def main(argv):
    update = "--update" in argv
    ports = [a for a in argv if not a.startswith("--")]
    if not ports:
        ports = sorted(d for d in os.listdir(os.path.join(ROOT, "ports"))
                       if os.path.isfile(os.path.join(ROOT, "ports", d, "upstream")))
    try:
        for port in ports:
            pinned, state, tag, gate, pin = check(port)
            print(port, state, tag, gate)
            if update and pin:
                write_pin(port, tag, pin[0], pin[1])
    except (urllib.error.URLError, OSError, ValueError, KeyError) as e:
        print("pin_update: GitHub's API: %s" % e, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

# Contributing

Thank you for helping. Bug reports, fixes, new titles and better patches are all welcome.

## How changes get in

- Every change, ours included, comes in as a pull request against `main`. A pull request needs the CI to
  pass: the ARM build, the host tests and the secret scan.
- A pull request that changes a title's engine or patch is built and tested on a MiSTer before it is
  merged. Say what you tested and on which release of Pinedra GPU.
- Contributions are under the repository's licences (GitHub's terms: what you contribute is under the
  licence of the files you change, the Mozilla Public License 2.0 for our own files, the upstream
  project's licence for a patch to it).

## Ground rules

- **No game data in the repository**, not even small pieces: no PAKs, WADs, GRPs, disc images, ROM sets,
  music or pictures from games. Pinedra Collection installs a player's own files and downloads free ones
  from their original hosts.
- **No source trees of engines.** A title's folder holds its recipe (`build.sh`, which clones the upstream
  at a pinned commit), the patches, its start script (`run.sh`) and a README.
- **Binaries go into release artifacts**, never into Git.
- Keep patches small and focused, one concern each where possible, so they can be sent upstream.

## A new title

1. A folder `ports/<id>/` with `build.sh` (upstream, pinned commit, patches, the build in the
   `pinedra-arm` container), `run.sh` (reads the player's settings through `settings.sh`), `VERSION`
   and a README.
2. Its entries in Pinedra Collection's per-title tables (`ports/config/`): the game itself (`config.c`
   GAMES), its install rules (`install.c`), its picture (`art.c`), its configuration file (`gamecfg.c`),
   its music (`music.c`), and a line in `ports/launcher/cores.txt`.
3. A line in the catalogue, `ports/README.md`.

The per-title tables end with `#ifdef PND_OVERLAY` hooks: a downstream build can add titles there
from files of its own without changing the public ones. A public build never defines `PND_OVERLAY`.

## Ports by others

A port its author releases on GitHub (gibletto's Marvel vs. Capcom 2 and Capcom vs. SNK 2, Turbochop's
Super Geometry Dust) has an `upstream` file in its folder: the repository, the release file's name and the
setup script Pinedra Collection runs on the MiSTer. The workflow "Third-party pins" checks the authors'
latest releases every 10 minutes and opens a pull request for a new one, with its pin (the tag, and the
file's SHA-256 from GitHub's digest). When the setup script is the same file as in the pinned release, the
pull request merges by itself once CI is green; when it changed, it waits for a review. Players get the new
release with the next Pinedra GPU release. Prereleases (nightlies) are left alone.

**Right after your release** (instead of within 10 minutes): ask us for a token, keep it as a secret
`PINEDRA_PINS_TOKEN` in your repository, and add a job at the end of your release workflow, after the files
are attached. The token can only start this repository's workflows, nothing else. `PORT` is your port's
folder here (`mvc2`, `cvs2`, `super-geometry-dust`):

```yaml
  pinedra-collection:
    needs: [attach]            # the job that attaches the release's files
    if: github.event_name == 'release' && !github.event.release.prerelease
    runs-on: ubuntu-24.04
    steps:
      - name: Tell Pinedra Collection about the release
        env:
          TOKEN: ${{ secrets.PINEDRA_PINS_TOKEN }}
        run: |
          curl -fsS -X POST -H "Authorization: Bearer $TOKEN" -H "Accept: application/vnd.github+json" \
            https://api.github.com/repos/pinedra-collection/collection/actions/workflows/third-party-pins.yml/dispatches \
            -d '{"ref": "main", "inputs": {"port": "PORT"}}'
```

Keep the release file's name as it is (`ports/<folder>/upstream` names it), and mark test builds as
prereleases.

## Style

C99 with GNU extensions, four spaces, lines up to about 120 columns. Comments say what and why in plain
English. Shell scripts run under the MiSTer's bash and busybox tools: test them there, not only on a PC
(busybox awk, for example, reads a name followed by a parenthesis as a function call).

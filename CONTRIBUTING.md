# Contributing

Thank you for helping. Bug reports, fixes, new titles and better patches are all welcome.

## How changes get in

- Every change, ours included, comes in as a pull request against `main`. A pull request needs the CI to
  pass ("CI result"): the host tests, the secret scan and the ARM builds of what it changes, Pinedra
  Collection or the titles whose folders it touches, all of them when it changes what the builds share
  (`runtime.lock`, `build.sh`, `tools/`, the workflows), none for text alone (`tools/ci_plan.sh`).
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

## Style

C99 with GNU extensions, four spaces, lines up to about 120 columns. Comments say what and why in plain
English. Shell scripts run under the MiSTer's bash and busybox tools: test them there, not only on a PC
(busybox awk, for example, reads a name followed by a parenthesis as a function call).

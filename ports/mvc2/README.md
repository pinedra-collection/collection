# Marvel vs. Capcom 2 (gibletto's port)

gibletto's port of Capcom's NAOMI arcade game: a byte-matching decompilation, ported to the PC, the
3DS, the PSP and the MiSTer. On the MiSTer it runs on the ARM and draws through the Pinedra driver.
gibletto maintains it in his own repository, and Pinedra Collection offers his MiSTer package as he
releases it, with his permission. Nothing of his is built, changed or carried here.

## Upstream

- <https://github.com/gibletto/mvc2-naomi-dc>, by gibletto. Licence: AGPL 3.
- The release Pinedra Collection installs: `VERSION` here (0.8.1), its MiSTer package
  `mvc2-mister-VERSION.tar.gz` from the release's assets, pinned by its SHA-256 in `build.sh`.

## This folder

| File | What |
|---|---|
| `VERSION` | The tag of his release that the catalogue names |
| `build.sh` | The SHA-256 pinned for his MiSTer package of that release |
| `fetch.sh` | Shared with `ports/cvs2`: checks the pin against his release and writes `source.txt` |

## Building

`build.sh WORKDIR` (or `./build.sh work mvc2` from the repository's top) asks GitHub's API for the
release named in `VERSION`: the API names each asset's SHA-256 and size, so nothing is downloaded at
build time, and his release's download count stays a count of players' installs. When GitHub names
another SHA-256 than the pinned one, the build stops. Out: `WORKDIR/mvc2-mister/` with `VERSION` and
`source.txt` (`URL SHA256 SIZE`), for `/media/fat/pinedra/mvc2/` on the MiSTer.

## How Pinedra Collection installs and starts it

- **Install.** Pinedra Collection downloads the package `source.txt` names from gibletto's GitHub into
  `/tmp`, checks its SHA-256 and runs the setup inside it (`Scripts/mvc2_setup.sh`). Before the first
  run it asks the player whether the setup may add its section to `MiSTer.ini`.
- **His setup** installs his MiSTer main program (`/media/fat/MiSTer_MVC2`), the game in
  `/media/fat/games/mvc2`, his menu entries under `_Other`, and the section `[MVC2 Pinedra]` with
  `main=MiSTer_MVC2` in `MiSTer.ini`, of which it keeps a dated copy. It writes only the files its
  package lists and never touches the game data, `env.txt` or the saves.
- **Updates.** A newer pin here makes the game count as not set up: Update on its page runs his setup
  again with the new release.
- **Launch.** Pinedra Collection hands the daemon the game's shortcut, which loads Pinedra's core as
  "MVC2 Pinedra" (his shortcuts' setname); his main program starts the game. `cores.txt` names it with
  the script `main`, so the daemon starts nothing itself. Started from Pinedra Collection, the core gets
  Collection's analog video settings and the OSD's Quit to Pinedra Collection; started from his own menu
  entries, the core's OSD keeps its own lines.
- **Settings.** The Version row chooses between the arcade and the Dreamcast version, among those whose
  files are there. The game's folder has no Move or Delete: his program and saves stay in
  `games/mvc2` on the SD card.

## The game data

The player's own, where his launchers look for it (`games/mvc2`, not `games/pinedra/mvc2`), on the SD
card, a USB drive or the network share:

- the arcade version: MAME's ROM set `mvsc2.zip` (or its files unzipped) in `games/mvc2/roms/mvsc2/`;
- the Dreamcast version: the player's own USA disc as an image (`.chd`, `.gdi` with its tracks, `.cue`
  with its `.bin` files, `.iso`, named with "Marvel" as dumps are) in `games/mvc2/disc/`.

Either one is enough. Pinedra Collection's Install game files puts them there from its install folder;
a `.7z` archive there is unpacked with 7-Zip's `7zr`.

## Credits

The port and its MiSTer package are gibletto's work; report problems with the game itself in his
repository.

# Capcom vs. SNK 2 (gibletto's port)

gibletto's port of Capcom's NAOMI arcade game: a byte-matching decompilation, ported to the PC, the
3DS, the PSP and the MiSTer, where it runs on the ARM and draws through the Pinedra driver. gibletto
maintains it in his own repository, and Pinedra Collection offers his MiSTer package as he releases it,
with his permission. Nothing of his is built, changed or carried here. It is packed and installed as
his Marvel vs. Capcom 2 is: see `ports/mvc2/README.md`.

## Upstream

- <https://github.com/gibletto/cvs2-naomi-dc>, by gibletto. Licence: AGPL 3.
- The release Pinedra Collection installs: `VERSION` here (0.5), its MiSTer package
  `cvs2-mister-VERSION.tar.gz` from the release's assets, pinned by its SHA-256 in `build.sh`.

## This folder

| File | What |
|---|---|
| `VERSION` | The tag of his release that the catalogue names |
| `build.sh` | The SHA-256 pinned for his MiSTer package; runs `../mvc2/fetch.sh` |

## Building

`build.sh WORKDIR` (or `./build.sh work cvs2` from the repository's top) checks the pinned SHA-256
against his release through GitHub's API, which names each asset's SHA-256 and size: nothing is
downloaded at build time, and the build stops when GitHub names another SHA-256. Out:
`WORKDIR/cvs2-mister/` with `VERSION` and `source.txt` (`URL SHA256 SIZE`), for
`/media/fat/pinedra/cvs2/` on the MiSTer.

## How Pinedra Collection installs and starts it

- **Install.** Pinedra Collection downloads the package `source.txt` names from gibletto's GitHub into
  `/tmp`, checks its SHA-256 and runs his setup inside it (`Scripts/cvs2_setup.sh`), after asking the
  player whether it may add its section to `MiSTer.ini`. His setup installs his MiSTer main program
  (`/media/fat/MiSTer_CVS2`), the game in `/media/fat/games/cvs2`, his menu entries under `_Other` and
  the section `[CVS2 Pinedra]`. A newer pin here has Update on its page run his setup again.
- **Launch.** The game's shortcut loads Pinedra's core as "CVS2 Pinedra"; his main program starts the
  game (`cores.txt`'s script `main`: the daemon starts nothing itself).
- **Settings.** The Version row chooses Arcade, Arcade USA or Dreamcast, among those whose files are
  there. No Move or Delete: his program and saves stay in `games/cvs2` on the SD card.

## The game data

The player's own, where his launchers look for it (`games/cvs2`, not `games/pinedra/cvs2`), on the SD
card, a USB drive or the network share:

- the arcade version: the GD-ROM as MAME has it, `gdl-0007a.chd` (Japanese) or `gdl-0008.chd` (US),
  with `cvs2gd.zip`, in `games/cvs2/roms/cvs2/`;
- the Dreamcast version: the player's own Japanese disc as an image (`.chd`, `.gdi` with its tracks,
  `.cue` with its `.bin` files, `.iso`, named "Capcom vs. SNK 2" as dumps are) in `games/cvs2/disc/`.
  For English, the `.dcp` file of Derek Pascarella's English translation patch (release 1.2) goes beside
  the unpatched disc: the game applies the patch itself.

One of them is enough. Pinedra Collection's Install game files puts them there from its install folder.

## Credits

The port and its MiSTer package are gibletto's work; report problems with the game itself in his
repository.

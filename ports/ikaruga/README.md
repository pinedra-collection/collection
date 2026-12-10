# Ikaruga (hust's port)

hust's port of Treasure's 2001 NAOMI shooter: the arcade version's program turned back from its machine code
into C and built to run natively, without emulating the arcade board. On the MiSTer it runs on the ARM and
draws through the Pinedra driver. hust maintains it in their own repository, and Pinedra Collection offers
its MiSTer package as released. Nothing of it is built, changed or carried here.

## Upstream

- <https://github.com/hellothere96/ikaruga-mister>, by hust. Licence: AGPL 3.
- The release Pinedra Collection installs: `VERSION` here (0.2.2, the release's tag `0.2.2`), its MiSTer
  package `ikaruga-mister-VERSION.tar.gz` from the release's assets, pinned by its SHA-256 in `build.sh`.
- From 0.2.2 the package also installs `games/ikaruga/bin/ikaruga-music`, which plays the game's music without
  the game: the Music Player runs it for Ikaruga's pieces (`ports/config/music.c`, `scan_ika`).

## This folder

| File | What |
|---|---|
| `VERSION` | The version of the release that the catalogue names |
| `build.sh` | The SHA-256 pinned for the release's MiSTer package |

`build.sh` uses `ports/mvc2/fetch.sh`, as gibletto's ports do. Releases from 0.2.2 on are tagged by the version
alone (`0.2.2`), as gibletto's are, so the pin needs no `TAG` (0.2.1's tag was `v0.2.1`).

## Building

`build.sh WORKDIR` (or `./build.sh work ikaruga` from the repository's top) asks GitHub's API for the
release: the API names each asset's SHA-256 and size, so nothing is downloaded at build time. When GitHub
names another SHA-256 than the pinned one, the build stops. Out: `WORKDIR/ikaruga-mister/` with `VERSION` and
`source.txt` (`URL SHA256 SIZE`), for `/media/fat/pinedra/ikaruga/` on the MiSTer.

## How Pinedra Collection installs and starts it

As gibletto's ports (`ports/mvc2/README.md`):

- **Install.** Pinedra Collection downloads the package `source.txt` names into `/tmp`, checks its SHA-256
  and runs the setup inside it (`Scripts/ikaruga_setup.sh`, `IKARUGA_FAT` for test trees). Before the
  first run it asks the player whether the setup may add its section to `MiSTer.ini`.
- **The setup** installs the port's MiSTer main program (`/media/fat/MiSTer_IKARUGA`), the game in
  `/media/fat/games/ikaruga`, a menu entry under `_Other`, and the section `[Ikaruga Pinedra]` with
  `main=MiSTer_IKARUGA` in `MiSTer.ini`, of which it keeps a dated copy. It writes only the files its
  package lists (`games/ikaruga/MANIFEST`) and never touches the game data, `env.txt` or the saves.
- **Launch.** Pinedra Collection hands the daemon the game's shortcut, which loads Pinedra's core as
  "Ikaruga Pinedra"; the port's main program starts the game. `cores.txt` names it with the script `main`.
- **Settings.** One version (the arcade game), so no Version row: the page has Analog video. The game's own
  options (Resolution, Mipmaps, 3D textures, the buttons) are in the core's OSD. Its folder has no Move or
  Delete: the program and the saves stay in `games/ikaruga` on the SD card.

## The game data

The player's own: the arcade game's GD-ROM as MAME's `ikaruga` set has it, `gdl-0010.chd` and `ikaruga.zip`
(which holds the DIMM board's PIC, `317-5081-jpn.pic`, whose key decrypts the disc), in
`games/ikaruga/roms/ikaruga/` on the SD card, a USB drive or the network share. Pinedra Collection's Install
game files puts them there from its install folder. The game's first start unpacks the GD-ROM into
`games/ikaruga/data/` beside it (under a minute, with a bar on the OSD).

## Credits

The port and its MiSTer package are hust's work; report problems with the game itself in its repository.

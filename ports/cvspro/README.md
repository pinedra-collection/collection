# Capcom vs. SNK Pro (gibletto's port)

gibletto's port of Capcom's NAOMI arcade game (Capcom vs. SNK: Millennium Fight 2000 Pro, 2001) and its
Dreamcast version: a byte-matching decompilation, ported to Windows, Linux and the MiSTer, where it runs
on the ARM and draws through the Pinedra driver. Since 1.2.0 it plays the first game, Capcom vs. SNK (2000),
too: the arcade's and its Japanese, USA and European Dreamcast discs. gibletto maintains it in a repository of its own, and
Pinedra Collection installs the MiSTer package released there. Nothing of it is built, changed or carried
here. It is packed and installed as Capcom vs. SNK 2 is: see `ports/cvs2/README.md` and
`ports/mvc2/README.md`.

## Upstream

- <https://github.com/gibletto/cvs-naomi-dc>, by gibletto. Licence: AGPL 3.
- The release Pinedra Collection installs: `VERSION` here, its MiSTer package
  `cvspro-mister-VERSION.tar.gz` from the release's assets, pinned by its SHA-256 in `build.sh`. That release
  alone: Pinedra Collection does not ask GitHub for a newer one (`pin_dir` in `ports/config/config.c`), a
  newer one comes with a new pin here.

## This folder

| File | What |
|---|---|
| `VERSION` | The tag of the release that the catalogue names |
| `build.sh` | The SHA-256 pinned for its MiSTer package; runs `../mvc2/fetch.sh` |

## Building

`build.sh WORKDIR` (or `./build.sh work cvspro` from the repository's top) checks the pinned SHA-256
against the release through GitHub's API, which names each asset's SHA-256 and size: nothing is
downloaded at build time, and the build stops when GitHub names another SHA-256. Out:
`WORKDIR/cvspro-mister/` with `VERSION` and `source.txt` (`URL SHA256 SIZE`), for
`/media/fat/pinedra/cvspro/` on the MiSTer.

## How Pinedra Collection installs and starts it

- **Install.** Pinedra Collection downloads the package `source.txt` names from GitHub into `/tmp`, checks
  its SHA-256 and runs its setup (`Scripts/cvspro_setup.sh`), after asking the player whether it may add
  the section to `MiSTer.ini`. As with gibletto's other two, the setup writes outside Pinedra's folders:
  the MiSTer main program (`/media/fat/MiSTer_CVSPRO`), the game in `/media/fat/games/cvspro`, a menu
  entry under `_Other`, `cvspro_setup.sh` and `cvspro_update.sh` in `Scripts`, and the section
  `[CVSPRO Pinedra]`. It brings no core and no driver of its own. `cvspro_setup.sh --uninstall` takes all of
  it away again and leaves the player's files and saves.
- **Launch.** The game's shortcut loads Pinedra's core as "CVSPRO Pinedra"; the port's main program starts the
  game (`cores.txt`'s script `main`: the daemon starts nothing itself).
- **Settings.** Version (Pro's Arcade or Dreamcast, or the first game's Arcade, Japan, USA or Europe, among those
  whose files are there; the port's OSD changes it too, Change game, for that session), Resolution (`PND_240P` in
  `games/cvspro/env.txt`), Analog video, Frame rate (`rate` in `cvspro.cfg` and `PND_HZ` in `env.txt`), for
  the arcade games Free play (`freeplay` in `cvspro.cfg`) and for the first game Unlock all (`unlock`; Pro has
  nothing to unlock). The board's region, the volume, custom colours and
  netplay are in the game's OSD. No Move or Delete: the program and saves stay in `games/cvspro` on the SD card.

## The game data

The player's own, where the port looks for it (`games/cvspro`, not `games/pinedra/cvspro`), on the SD
card, a USB drive or the network share:

- the arcade version: MAME's `cvsgd` set, the GD-ROM `gdl-0004.chd` with `cvsgd.zip`, in
  `games/cvspro/roms/cvs/`;
- the Dreamcast version: the player's own Japanese disc (T-1247M) as an image (`.gdi` with its tracks,
  `.cue` with its `.bin` files, `.chd`, `.iso`) in `games/cvspro/disc/`. For English, the `.xdelta` file of
  Justin Gibbins's English translation patch goes beside it: the port applies it to the disc's files at its
  next start and keeps what it made with the saves. The disc's image is not changed.
- the first game's arcade version: MAME's `capsnk` set, `capsnk.zip`, in `games/cvspro/roms/cvs/`;
- its Dreamcast versions: the player's own Japanese (T-1217M), USA (T-1218N) or European (T-7017D) disc, as an
  image in `games/cvspro/disc/` too.

One of them is enough. Pinedra Collection's Install game files puts them there from its install folder:
a `.gdi` or `.cue` by the disc's own header (its product number), a `.chd` or `.iso` by its name. "Capcom vs.
SNK" is in the names of three games, so these rules and Capcom vs. SNK 2's each leave the other's discs
where they are. The port reads the images at the top of `disc/` only, so a second `.gdi` whose tracks have the same
names as the first's (`track03.bin`) stays in the install folder: a `.chd` of it fits (`ports/config/tests/cvspro_install.sh`).

## The names in the Music Player

The Dreamcast disc's pieces have the names of the game's own Sound test (Option), in its order.

## Credits

The port and its MiSTer package are gibletto's work; report problems with the game itself in
[its repository](https://github.com/gibletto/cvs-naomi-dc/issues). The English translation patch is
[Justin Gibbins's](https://romhackplaza.org/translations/capcom-vs-snk-millennium-fight-2000-pro-english-translation-sega-dreamcast).

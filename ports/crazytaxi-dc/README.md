# Crazy Taxi Dreamcast (Pinedra's port)

Sega's Dreamcast version of Crazy Taxi, from 2000, as a program of its own on the MiSTer's ARM: the
[crazy-taxi-decomp](https://github.com/consolesplayingconsoles/crazy-taxi-decomp) project's decompilation of the
game and its native port, carried to the [Pinedra SPEC VR2 core](https://github.com/pinedra-collection/pinedra-gpu-spec-vr2),
which draws for it as the console's graphics chip did. The port has a repository of its own, and Pinedra Collection
offers its MiSTer package as released there. Nothing of it is built or carried here.

It is laid out as the arcade game is (`ports/crazytaxi/README.md`, which describes the pattern).

## Upstream

- <https://gitlab.com/catallo/crazy-taxi-dreamcast-port>. Its README says what it stands on and what is whose.
- The release Pinedra Collection installs: `VERSION` here, its MiSTer package `crazytaxi-dc-mister-VERSION.tar.gz`,
  pinned by its SHA-256 in `build.sh`. The package holds the program and a script that prepares the data folder.
  Nothing of the disc is in it.

## This folder

| File | What |
|---|---|
| `VERSION` | The port's release that the catalogue names |
| `build.sh` | Downloads the pinned package, checks its SHA-256 and writes `source.txt` |
| `run.sh` | Pinedra's start script for the game |

## Building

`build.sh WORKDIR` (or `./build.sh work crazytaxi-dc` from the repository's top), as the arcade game's. Out:
`WORKDIR/crazytaxi-dc-mister/` with `run.sh`, `VERSION` and `source.txt`, for `/media/fat/pinedra/crazytaxi-dc/`.

## How Pinedra Collection installs and starts it

As the arcade game, with these differences:

- **Install game files** takes the disc's image from the install folder into `games/pinedra/crazytaxi-dc/disc`:
  a `.gdi` or a `.cue` with its track files, with Crazy Taxi in its name, or a folder of that name that holds them.
- **Launch.** The shortcut loads the core as "p_Crazy Taxi Dreamcast". The first start runs the package's
  `prepare.py`, which takes the disc's files out of the image into the data folder, in about a minute.
- **Saves** go to the folder `vmu` in the data folder, the game's memory card.

## The game data

The player's own disc: the European release, "Crazy Taxi (Europe) (En,Ja)". The program is built from that
release's code, and `prepare.py` knows the disc by its program file. Another release's image is told and not
unpacked. A `.chd` is not read: `chdman extractcd` turns it into a `.cue` with its tracks.

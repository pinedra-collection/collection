<p align="center"><img src="assets/branding/png/pinedra-banner.png" alt="Pinedra" width="100%"></p>

# Pinedra Collection

Pinedra Collection is a collection of games, apps and demos for the MiSTer FPGA, drawn by
[Pinedra GPU](https://github.com/catallo/pinedra-gpu), a 3D GPU core. It lists the titles, installs their
files from game data you own, downloads the free ones, keeps their settings, plays their music, and starts
them.

## Installing

**With update_all** (your MiSTer on the network):

1. Download [downloader_pinedra_gpu.ini](https://raw.githubusercontent.com/pinedra-collection/db/main/downloader_pinedra_gpu.ini)
   and put it into your SD card's top folder, next to `downloader.ini`.
2. Run `update_all`. It fetches Pinedra's files, and keeps them up to date every time you run it again.
3. Once: in MiSTer's menu, Scripts, then `pinedra_setup`.
4. Start **Pinedra Collection** from the "Pinedra Collection" folder in MiSTer's menu. It shows every title,
   installs the ones you pick from your own copy of the game, and downloads the free ones.

**Offline:** download `pinedra_install.sh` and `pinedra-gpu-DATE.tar.gz` from the
[latest release](https://github.com/pinedra-collection/collection/releases/latest), copy both into your
SD card's `Scripts` folder, then run `pinedra_install` from MiSTer's Scripts menu.

Installed from pinedra.ai before? Nothing to change: it mirrors these releases. The
[player's guide](release/README.md) has the rest: the games, their settings, CRTs, updates and removing
Pinedra again.

## For developers

This repository holds Pinedra Collection, everything a Pinedra Collection release has except the GPU's core
and driver:

| Folder | What |
|---|---|
| `ports/config/` | Pinedra Collection, the launcher's UI (C, SDL2 and OpenGL 1.x) and its host tests |
| `ports/launcher/` | The daemon that starts a game when MiSTer loads its core, the shared settings reader, the one-time setup for update_all, the engine downloader |
| `ports/<game>/` | One folder per title in the catalogue: the recipe that builds its engine for the MiSTer (the upstream project and commit it pins, the patches we maintain) and its start script |
| `ports/README.md` | The catalogue: every title, its engine, where its data comes from |
| `release/` | The offline installer, the player's guide and the changelog |
| `assets/branding/` | The Pinedra logo and palette, under their own terms (`assets/branding/BRAND.md`) |
| `build.sh`, `runtime.lock` | The build from a clean checkout, and the pinned runtime it builds against |

Not in this repository:

- **The GPU core and the driver.** They have repositories of their own:
  [pinedra-gpu](https://github.com/catallo/pinedra-gpu) (the core, GPL 3) and
  [pinedra-driver](https://github.com/catallo/pinedra-driver) (the driver and the runtime, LGPL 3).
  Each Pinedra Collection release ships them. For building, the runtime dev bundle (`runtime.lock`) brings
  the headers, the open libraries and a link stub of the driver.
- **The engines' source trees.** Each recipe clones its upstream at a pinned commit and applies our
  patches. Independently maintained ports (gibletto's Marvel vs. Capcom 2 and Capcom vs. SNK 2,
  Turbochop's Super Geometry Dust) stay in their own repositories: the catalogue names their tested
  release by its SHA-256, and Pinedra Collection downloads it from there when a player installs it.
- **Game data.** Commercial game files (PAKs, WADs, GRPs, disc images, ROM sets) come from the player's
  own copy. Pinedra Collection installs them from the install folder; for shareware and freeware it
  downloads the original archives from their hosts and checks them by SHA-256.

## Building

You need Linux (or WSL2) with Docker and git. The build runs in a container with Debian bullseye's ARM
cross compiler (glibc 2.31, as on the MiSTer).

```sh
git clone https://github.com/pinedra-collection/collection.git
cd collection
./build.sh work                  # Pinedra Collection and the launcher
./build.sh work openlara         # ... and a title's engine (or: all)
```

`build.sh` downloads the runtime dev bundle that `runtime.lock` pins, checks its SHA-256, builds the
`pinedra-arm` container from the bundle's Dockerfile when it is not there, and runs the build scripts.
`work/config-mister/` then holds Pinedra Collection, `work/<game>-mister/` each title's files, as they go
into `/media/fat/pinedra/` on the MiSTer.

## Testing

**On the PC.** Pinedra Collection's install rules, add-on lists and picture formats have host tests that
build with a plain C compiler:

```sh
cd ports/config && bash tests/run.sh
```

**On a MiSTer.** Install Pinedra Collection as a player does (its update_all database or offline installer),
then copy your build over it: `work/config-mister/pinedra-config` to `/media/fat/pinedra/config/`, a
title's folder to `/media/fat/pinedra/<game>/`. Keep a copy of the files you replace; update_all or the
offline installer's repair puts the released ones back. Your settings (`/media/fat/pinedra/settings/`)
and your games' data and saves (`/media/fat/games/pinedra/`) are not part of the package and stay as
they are.

## Contributing

Pull requests are welcome: see `CONTRIBUTING.md`. Bug reports go to the issues.

## Licences

Our own code here (Pinedra Collection, the launcher, the build recipes) is under the Mozilla Public
License 2.0 (`LICENSE`). Each patch in `ports/<game>/` is a change to its upstream project and under that
project's licence. The logo and the name have their own terms (`assets/branding/BRAND.md`). Third-party
components and their licences: `NOTICE.md`.

# Urusei Yatsura – Koi no Survival Birthday

This is sukoshi1507's English port of the FM77AV adventure. Collection downloads
the ARM program and its interface from the [port release](https://github.com/sukoshi1507/urusei-pinedra/releases/tag/v0.1.0).
The MiSTer needs a connection for installation. Play works offline.

## Install

Put your own unmodified archive in the Collection install folder.

- `Urusei-Yatsura-Koi-no-Survival-Birthday_FM-7_JA_Neo-Kobe-Release.zip`
- 3,399,199 bytes
- SHA-256 `728fa296d3da4b44a4eff6f4fb8d3b5979736fa55b9b0331c433956885dd03d0`

Leave it zipped. The installer checks the entire archive before moving it.
The MSX version and repacked ZIPs will not work.

The game's two archives from the Neo Kobe FM-7 set work as well, as they are:

- `Urusei Yatsura - Koi no Survival Birthday (FM77AV) [FD].7z`
- `Urusei Yatsura - Koi no Survival Birthday (FM77AV) [extras].7z`

The installer takes the three disks, the manual and the map out of them, by
their names and sizes, and removes the archives. The same five files unpacked
work too. The launcher checks their SHA-256 at each start.

The launcher reads three disks and two PDFs into a temporary directory.
Disk changes are automatic. The original save disk stays inside the ZIP.
It is not taken from the set's archives, and the game does not need it.

## Play

Select **Play game** and **New Game**. Classic is the default.
X or Tab on New Game switches between Classic and Explore. Explore has
fixed encounters and lets you recover after traps.

| Action | Controller | Keyboard |
|---|---|---|
| Choose and confirm | D-pad and A | Arrows and Enter |
| Back or leave at the action menu | B | Esc |
| Open map | Y | M |
| Change map floor | X | Tab |
| Pin a visited location | Right shoulder | P |
| Wait one turn in Classic | Left shoulder | W |
| Save at the Classic action menu | X, Up, A | Tab, Up, Enter |

Save before leaving. **Continue** reads `Urusei-Classic.sav` beside the ZIP or the disks.
Back up this file before removing game data. The menu defaults to Cancel
when saving. Ordinary exploration has no background music. **Music** on
the second actions page plays a selection until the next button press.
Game Over and the endings start music automatically.

## Packaging and tests

The pinned archive contains the SDL2 program, generated English UI panels
and notices for ymfm and stb_image. The program includes an English text
adaptation. It reads scripts, pictures and sound from the player's disks.
The tile is the upper part of the MSX2 edition's box, from libretro-thumbnails.

Run `tools/titles.py` and `bash ports/urusei/install_test.sh` from the repository
root. The test substitutes a local checksum for a synthetic file in a second
build of the installer, and a stand-in for 7zr lists and unpacks the set's two
archives. No game files are needed.

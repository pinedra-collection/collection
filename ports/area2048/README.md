# AREA2048

Clear ten scenes per area and survive all five areas before time runs out.

This is an unofficial fan port by sukoshi1507 for Pinedra Collection.
Jumpei Isshiki (HELLO WORLD PROJECT) created the original game. M-HT adapted it to
D 2 and SDL2. The original readme credits Andrew Walker for voice data.

## Build

The BSD 2-Clause game is pinned to [M-HT/area2048 at 6778f62c](https://github.com/M-HT/area2048/tree/6778f62cba29ca3c7568c453e7fb6bbcf382ad51).
The recipe applies `area2048-pinedra.patch` and builds shinichiro.h's libBulletML
from [ledyba/noiz2sa at 15a73922](https://github.com/ledyba/noiz2sa/tree/15a739226b3a3bda2639d99ce61b5f69afd9f178/src/bulletml)
with the D bridge from the Torus Trooper port. See `LICENSE-AREA2048.txt` and
`LICENSES-libraries.txt` for the game, libBulletML, TinyXML, Boost smart_ptr,
BindBC-SDL and Phobos. The runtime supplies OpenGL, SDL2, SDL2_mixer and Ogg Vorbis playback.

With Collection's runtime in WORKDIR and the pinedra-arm image available, run
`bash ports/area2048/build.sh WORKDIR` from the Collection root. GDC 10 builds
`WORKDIR/area2048-mister/` for `/media/fat/pinedra/area2048/`.
The launcher uses 640 × 480 with vertical sync on by default.
Collection can also select 720 × 540 and 960 × 540. Other sizes fall back to 640 × 480.

## Audio

The runtime's built-in stb_vorbis decoder rejects these Ogg tracks. If
`Mix_LoadMUS` fails, `vorbis.c` uses the runtime's libvorbisfile to stream
the original tracks through a seekable PCM reader for SDL_mixer. The data
archive is unchanged. No conversion or separate music download is required.

## Get the game

Use Collection's Get the game or copy the contents of the archive's
`data/` folder to `pnd_data` (default `/media/fat/games/pinedra/area2048/`).
The archive includes the original artwork, patterns, audio, readmes and
BSD licence. It excludes player scores, settings and personal replays.
Rebuild with Info-ZIP and `bash ports/area2048/data.sh /path/to/area2048`
using a local upstream clone.

- [area2048-data-6778f62c-v1.zip](https://github.com/sukoshi1507/aba-games-data/releases/download/area2048-6778f62c-v1/area2048-data-6778f62c-v1.zip)
- SHA-256 `310c8e7dc9f3b22572f78de8e73a307731e00012bbb53cf381d6bd5717de34fd`

## Controls and saves

| Pad | Default keyboard | Action |
|---|---|---|
| D-pad / left stick | Arrows | Move or choose an option |
| A / Y | Z | Start, confirm, shoot |
| B / X | X | Wide shot, cancel in menus, play the last run at the title |
| Start | P | Pause or resume |
| Select | | Return to title while paused or during a replay |
| | Esc | Quit |

The options menu retains the four keyboard layouts. The data directory holds
one high score per difficulty in `score.dat` and the keyboard layout and volumes in
`config.dat`. At the end of a run, on returning to the title from pause or on a normal
exit during play, the game also saves `replay/last.rpl`. Each save uses a temporary file
and rename. A failed write is logged and play can continue.

Personal replays record the seed, difficulty, bonus timer phase and the held and newly
pressed buttons for each simulation tick, up to one hour. Each tick also records whether
the stage waited for a voice to finish. Version 0.1.0 replays lack this timing and are
ignored until a new run replaces them. Scores are unaffected. Replays and the original
automatic demo never submit scores or replace the recording. Use the same build for playback.

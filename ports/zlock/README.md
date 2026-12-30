# Z-LOCK

Let enemies lock onto your ship to increase its firepower. Press the shot button
to open the mode menu. Up and down select a mode. Left and right change the
starting sector or ship when available.

This is an unofficial fan port (portage de fan) by sukoshi1507 for Pinedra Collection.
Jumpei Isshiki (HELLO WORLD PROJECT) created Z-LOCK. M-HT adapted it for D 2 and SDL2.

## Build

With the Collection runtime in WORKDIR and the pinedra-arm image available,
run `bash ports/zlock/build.sh WORKDIR` from the Collection root.
The script applies `zlock-pinedra.patch` to
[M-HT/z-lock at 2b0cac32](https://github.com/M-HT/z-lock/tree/2b0cac32ed5df982bc0ba9d92112bf79e6e7a179).
It builds the game with GDC 10 and libBulletML from
[ledyba/noiz2sa at 15a73922](https://github.com/ledyba/noiz2sa/tree/15a739226b3a3bda2639d99ce61b5f69afd9f178).
The C++ bridge is shared with the Torus Trooper port. SDL2, SDL2_mixer,
Ogg Vorbis and OpenGL come from the runtime. See `LICENSE-Z-LOCK.txt`
(BSD 2-Clause) and `LICENSES-libraries.txt` for credits.

The output directory `WORKDIR/zlock-mister/` is for `/media/fat/pinedra/zlock/`.
The launcher uses 640 × 480 with vertical sync on by default.

## Audio

The runtime's built-in stb_vorbis decoder rejects these Ogg tracks. If
`Mix_LoadMUS` fails, `vorbis.c` uses the runtime's libvorbisfile to stream
the original tracks through a seekable PCM reader for SDL_mixer. The data
archive is unchanged. No conversion or separate music download is required.

## Get the game

Use Collection's Get the game or copy the contents of the archive's
`data/` folder to `pnd_data` (default `/media/fat/games/pinedra/zlock/`).
The archive includes the original artwork, patterns, audio, readmes and
BSD licence. It excludes player scores, settings and personal replays.
Rebuild with Info-ZIP and `bash ports/zlock/data.sh /path/to/z-lock`
using a local upstream clone.

- [zlock-data-2b0cac32-v1.zip](https://github.com/sukoshi1507/aba-games-data/releases/download/zlock-2b0cac32-v1/zlock-data-2b0cac32-v1.zip)
- SHA-256 `a0005135e08a35a99d81dd60296bf6b982055d55ed616eb198b02d3bd13b9962`

## Controls and saves

| Pad | Keyboard | Action |
|---|---|---|
| D-pad / left stick | Arrows / WASD | Navigate and move |
| A / Y | Z | Confirm, fire, leave replay |
| B / X | X | Watch last run from title, back in menus, special in play |
| Start | P | Pause or resume |
| Select during pause | Esc in play | Return to title |
| Exit in menu | Esc at title | Quit |

Scores (`score.dat`), settings and unlocked sectors (`config.dat`) and
the last run (`last.rep`) live in the data directory. The patch saves a
player's run on game over, completion, return to title or normal shutdown.
Only a completed Time Attack can improve its time. Saves use a temporary
file followed by a rename. Write errors are logged and play can continue.

The replay stores the initial sector, mode, ship, random seed, music selection
state and input pairs. Playback and the original attract demo leave scores
and the last recording untouched. Recordings larger than 16 MiB are skipped.

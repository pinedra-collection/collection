# Titanion

Choose Classic, Basic or Modern, then shoot and use the beam to capture enemies or provoke them.

This is an unofficial fan port (portage de fan) by sukoshi1507 for Pinedra Collection.
Kenta Cho (ABA Games) created the original game. M-HT ported it to D 2 and SDL2.

## Build

The patch `titanion-pinedra.patch` applies to [M-HT/titanion at f286b876](https://github.com/M-HT/titanion/tree/f286b876a9ae03a0bc7f0553aa9ac8c1dfc88a8c)
under the game's BSD 2-Clause licence. See `LICENSE-Titanion.txt` and `LICENSES-libraries.txt`.

With Collection's runtime in WORKDIR and the pinedra-arm image available, run
`bash ports/titanion/build.sh WORKDIR` from the Collection root. The build uses GDC 10 and
produces `WORKDIR/titanion-mister/` for `/media/fat/pinedra/titanion/`.
The launcher defaults to 640 × 480 with vertical sync on and respects Collection's display settings.

## Get the game

Run `bash ports/titanion/data.sh /path/to/titanion` with a local upstream clone and Info-ZIP.
The archive contains the original images, sounds, readmes and licence under `data/`.
Copy the contents of that folder into `pnd_data` (default `/media/fat/games/pinedra/titanion/`).

- [titanion-data-f286b876-v1.zip](https://github.com/sukoshi1507/aba-games-data/releases/download/titanion-f286b876-v1/titanion-data-f286b876-v1.zip)
- SHA-256 `03cc78e919ca2c7c6ef73b45f6beee7ed2ad7d37c155f3634b1661ed50deb210`

## Controls and saves

| Pad | Keyboard | Action |
|---|---|---|
| D-pad / left stick | Arrows | Move |
| Start | P | Pause or resume |
| Up / Down | Up / Down | Select mode |
| A / Y | Z | Start or fire |
| B / X | X | Capture or provoke |
| Select | Esc | Return to title while paused or after defeat |

The title plays the last recording automatically. Esc also returns from play and quits at the title.

At game over, on leaving a run or on normal shutdown, the game saves the high scores
(`ttn.prf`) and last run (`replay/last.rpl`) in the data directory.
Each file is replaced after its temporary copy has been closed.

## Rendering

During play the background ring uses eight cross sections instead of sixteen.
The renderer reuses geometry calculations across the two halves, batches HUD
strokes and groups adjacent particle trails. Title and replay playback keep
the original drawing paths and ring density.

In-game triangle particles share a line batch with adjacent streaks. At
640 × 480 the game also rasterizes common score digits and mode letters
once before the first swap. The cache keeps each fractional pixel alignment
used by the two text sizes. Other sizes, rotated text and replay playback
still use vector glyphs. If the texture copy reports an OpenGL error, the
game keeps the vector path.

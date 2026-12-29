# A7Xpg

Collect gold at speed to fill the power gauge. Once invincible, chase enemies for bonus points.

This is an unofficial fan port (portage de fan) by sukoshi1507 for Pinedra Collection.
Kenta Cho (ABA Games) created the original game. M-HT ported it to D 2 and SDL2.

## Build

The patch `a7xpg-pinedra.patch` applies to [M-HT/a7xpg at df72844f](https://github.com/M-HT/a7xpg/tree/df72844f69fe519f9edc5d864ab7abffede11a89)
under the game's BSD 2-Clause licence. See `LICENSE-A7Xpg.txt` and `LICENSES-libraries.txt`.

With Collection's runtime in WORKDIR and the pinedra-arm image available, run
`bash ports/a7xpg/build.sh WORKDIR` from the Collection root. The build uses GDC 10 and
produces `WORKDIR/a7xpg-mister/` for `/media/fat/pinedra/a7xpg/`.
The launcher defaults to 640 × 480 with vertical sync on and falls back to this size for unsupported modes.
At 800 MHz the opening sequence averaged 60 fps at 480 × 360, 640 × 360, 640 × 480 and 720 × 540.
The fifth option, 960 × 540, averaged 59.44 fps with a one-second minimum of 58.

## Get the game

Run `bash ports/a7xpg/data.sh /path/to/a7xpg` with a local upstream clone and Info-ZIP.
The archive contains the original images, sounds, readmes and licence under `data/`.
Copy the contents of that folder into `pnd_data` (default `/media/fat/games/pinedra/a7xpg/`).

- [a7xpg-data-df72844f-v1.zip](https://github.com/sukoshi1507/aba-games-data/releases/download/a7xpg-df72844f-v1/a7xpg-data-df72844f-v1.zip)
- SHA-256 `aa9e83a24600bcde8f12a735a508b320afcb502c6aa51af59b89b83beea349e6`

## Controls and saves

| Pad | Keyboard | Action |
|---|---|---|
| D-pad / left stick | Arrows | Move |
| Start | P | Pause or resume |
| A / Y | Z | Start |
| B / X | X | Watch the last run from the title |
| Any face button | Z / X | Boost during play |
| Select | | Return to title from pause, game over or replay |
| | Esc | Quit |

The patch adds replay support. It records the initial stage, random seed and one input byte per simulation tick.
A continue begins a new recording at the current stage. Playback leaves scores and the recording untouched.

At game over, on leaving a run or on normal shutdown, the game saves the high scores
(`a7xpg.prf`) and last run (`replay/last.rpl`) in the data directory.
Each file is replaced after its temporary copy has been closed.

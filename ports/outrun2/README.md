# OutRun 2006 Coast 2 Coast (ArkRetro's ORC2CDC)

ArkRetro's own engine for the Dreamcast, which plays the PlayStation 2 game's data, built to run natively on the MiSTer's ARM.
The [Pinedra SPEC VR2 core](https://github.com/pinedra-collection/pinedra-gpu-spec-vr2) draws for it as the Dreamcast's graphics
chip did. The port has a repository of its own, and this folder holds the pin of its release and the scripts around it. There is
no connection with SEGA or the owners of the trademarks.

## Upstream

- The engine: <https://github.com/ArkRetro/ORC2CDC>, branch `rev-1.1`. PORT BY ARKRETRO.
- The port: <https://github.com/albconde/ORC2CDC>, branch `pinedra`, published with ArkRetro's permission. ORC2CDC has no
  licence of its own.
- The converter, which players run on a PC: <https://www.patreon.com/posts/177994887>.
- The release: `outrun2-mister-<version>.tar.gz`, pinned by its SHA-256 in `build.sh`. It holds the program, `prepare.py`,
  `extras/ps2make` and `licenses/`, and nothing of the game's data.

## This folder

| File | What |
|---|---|
| `port.toml` | What Pinedra Collection and the documents say about it, and its install rules |
| `VERSION` | The port's version |
| `build.sh` | Downloads the pinned release, checks its SHA-256 and writes `source.txt` |
| `run.sh` | The start script |
| `prepare.sh` | Checks the player's disc image, and makes the rest from the PS2 disc's image where there is one |
| `install_code.inc` | Tells the two discs by what is inside (below) |
| `install_test.sh` | The install rules' test, on made-up files |

## The game data

All of it is the player's own, from the European PlayStation 2 disc (SLES-53998, version 1.02).

| In `games/pinedra/outrun2` | What |
|---|---|
| `disc/` | The disc image that ArkRetro's converter makes: `disc.gdi`, `track01.iso`, `track02.raw`, `track03.iso` (1 GB). Made with its Rev 3.9.17 to 3.9.30 |
| `prepared` | `prepare.sh`'s note: where the data track is, and its language |
| `ps2/*.iso` | Optional: the PS2 disc's image (1.8 GB). The game plays its music, voices and films from it |
| `EXTRAS.DAT`, `UVPLACES.DAT`, `CAMPCARS.DAT`, `REFLECT.DAT` | Made from that image: scenery, cars, endings, reflections and texture places that the converted disc lacks (102 MB) |
| `LANG_EN.DAT`, `LANG_FR.DAT`, `LANG_DE.DAT`, `LANG_IT.DAT`, `LANG_ES.DAT` | Made from it too: the texts in each language (33 MB each) |
| `saves/` | The memory card |

With the converted disc alone the game plays in that disc's language. With the PS2 disc's image it is the Multilingual version, and
the game's Options have a row for the texts and one for the voices. Making those files takes about three minutes on the MiSTer.
If that was cut short, the game's next start makes them, with a black screen meanwhile. If they can't be made, for example with
no room on the card, the game starts as the Dreamcast version and tries again at the next start.

An update of the program makes nothing again. What a later version needs besides is in `MORE.DAT`, a few KB, which `prepare.sh`
makes at the game's next start.

**Why `install_code.inc`.** Up to 3.9.29 the converter's other game, RetroCars, has the same product number and version in its
header, so `dreamcast-disc` would take both, and only the header's title tells them apart. Since 3.9.30 the product numbers are
`ORC2CDC-C` and `ORC2CDC-R`. The rules take the old discs and the new ones. The PS2 disc's image has no name that players agree on, so
it is known by its volume's name and by the program on it, `SLES_539.98`, which only the European disc has.

**The PS2 disc's image later.** Pinedra Collection offers "Install game files" only while a game has no files, so the image has to be
there at the first install. The game's page and the guide say so.

## How it behaves

- The picture is 640 x 480, 4:3.
- The processor runs at the clock chosen in Settings, General while the game runs. 1000 MHz is best.
- The performance overlay is the port kit's and reads the setting itself.
- Quit to Pinedra Collection, or Start and Select together, saves what the game had not saved yet, then ends the program.
- In a race the right stick changes the song, left and right, and the list it is from, up and down. Locked songs are passed over. The D-pad steers.
- Pads with motors vibrate, through Linux's force feedback. The game's Options set how strong, 0 to 10. Tested only with a DualSense by Bluetooth.
- The program ends with 75 when another core was loaded, with 6 when its core stops answering, and with 7 when it did not start.

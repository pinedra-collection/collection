# Blood (WindyCityJess's port of NBlood)

<https://github.com/WindyCityJess/MiSTer-Boomer-Shooter-Collection>. Nothing of it is built or carried here: Pinedra
Collection downloads the release's package, `blood-pinedra-collection-VERSION.tar.gz`, and unpacks it into
`pinedra/blood`. The package holds the program (`nblood`), NBlood's own `nblood.pk3` and the licences, no game data.

| File | What |
|---|---|
| `VERSION` | The release's version |
| `build.sh` | The SHA-256 pinned for the release's package |
| `run.sh` | Pinedra's start script: the player's settings (`settings.sh`), the renderer's settings, then `nblood` |
| `cryptic.sh` | Cryptic Passage: `run.sh` with the add-on's files and its own saved games |
| `port.toml` | The two games' entries, install rules and texts |
| `install_test.sh` | The host check of the install rules, on made-up files |

## The program

NBlood (nukeykt's port of Blood, on EDuke32's engine) with Polymost drawing through fixed-function OpenGL 1.x, the
Pinedra driver's `libGL` and its SDL2. Its source: ItsDanik's MiSTer fork of NBlood
(<https://github.com/ItsDanik/NBlood>, branch `mister`) with the port's repository's changes, which are
`games/Blood/build-tools/` (the MiSTer changes), `games/Blood/pinedra/nblood-pinedra.patch` (the Pinedra GPU) and the
build recipe beside it (`build.sh`), and the MiSTer library it links, `shared/Hybrid_MiSTer`.

## The game data

The files of the player's own One Unit Whole Blood, version 1.21 (GOG's, or the CD's), in `games/pinedra/blood/`:
`BLOOD.RFF` (9,570,681 bytes), `SOUNDS.RFF` (28,552,775 bytes), `GUI.RFF`, `SURFACE.DAT`, `BLOOD.INI` and
`TILES000.ART` to `TILES017.ART`. Cryptic Passage's files go into `cryptic/` there: `CRYPTIC.INI`, the `CP*.MAP`
files, `CPART07.AR_` and `CPART15.AR_`. Not needed: `blood02.ogg` to `blood09.ogg`, the CD's music, a file a track,
beside `BLOOD.RFF`; without them the game plays its MIDI music.

The CD has these files inside its installer's archive, `DATA.Z` (InstallShield 3). The install takes that file
alone as the whole game (`install_code.inc` tells it from other games' `data.z` by `BLOOD.RFF` in its table), and
`prepare.sh` takes the files out of it right afterwards with `dataz.py`, a reader of that archive format and of
PKWARE's "implode" packing in Python alone, so nothing is added to the port's release. `run.sh` does the same for a
folder filled by hand. `dataz_test.sh` checks both on archives that `dataz_make.py` makes of made-up files.

What the game writes is in `pinedra/` of the data folder (`pinedra-cp/` for Cryptic Passage): `nblood.cfg`, the
saved games and the screenshots. So Move takes it along.

Licences: the game code is under the GNU General Public License 2, the engine under Ken Silverman's BUILD licence;
the package holds both texts and a `THIRD-PARTY.txt` that names each part.

Credits: NBlood is nukeykt's (<https://github.com/nukeykt/NBlood>), on EDuke32
(<https://voidpoint.io/terminx/eduke32>) and Ken Silverman's Build engine. Its MiSTer port is ItsDanik's
(<https://github.com/ItsDanik/NBlood_MiSTer>); the port for the Pinedra GPU, on that, is WindyCityJess's.

This port was developed with the assistance of AI.

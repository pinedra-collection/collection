# Carmageddon (WindyCityJess's port of Dethrace)

<https://github.com/WindyCityJess/MiSTer-Boomer-Shooter-Collection>. Nothing of it is built or carried here: Pinedra
Collection downloads the release's package, `carmageddon-pinedra-collection-VERSION.tar.gz`, and unpacks it into
`pinedra/carmageddon`. The package holds the program (`dethrace`) and the licences, no game data.

| File | What |
|---|---|
| `VERSION` | The release's version |
| `build.sh` | The SHA-256 pinned for the release's package |
| `run.sh` | Pinedra's start script: the player's settings (`settings.sh`), the pad's buttons, then `dethrace --opengl` |
| `splatpack.sh` | The Splat Pack: `run.sh` with the data in `SPLATPAK/` |
| `port.toml` | The two games' entries, install rules and texts |
| `install_test.sh` | The host check of the install rules, on made-up files |

## The program

Dethrace, the dethrace-labs reimplementation of Carmageddon (<https://github.com/dethrace-labs/dethrace>), with
Argonaut's BRender 1.3.2. The game runs in its 3dfx mode (640 x 480, the Voodoo version's textures, fog and smoke),
and BRender's OpenGL driver draws through fixed-function OpenGL 1.x, the Pinedra driver's `libGL` and its SDL2. Its
source is in the port's repository: `games/Carmageddon/dethrace`, with the design and the measurements in
`games/Carmageddon/PINEDRA.md`, and the MiSTer library it links in `shared/Hybrid_MiSTer`.

The game has one size, 640 x 480: the page shows no other. The 2D (HUD, pratcam, menus) is drawn from the game's
320 x 200 art over the 640 x 480 3D, which holds 60 pictures a second in a race.

## The game data

The player's own Carmageddon Max Pack (GOG's or Steam's), from the installed game's folder:

- `CARMA/DATA` whole, to `games/pinedra/carmageddon/DATA` (its `GENERAL.TXT` has 3,976 bytes), and `CARMA/MUSIC`
  (`Track02.ogg` to `Track09.ogg`, not needed) to `MUSIC`.
- For the Splat Pack, the folder `CARSPLAT` to `SPLATPAK` (its `DATA/GENERAL.TXT` has 4,288 bytes).

The game keeps its options and saved games in its `DATA` folder (`OPTIONS.TXT`, `SAVEGAME`) and Dethrace its own
settings in `config/`, all in the data folder. So Move takes them along.

Licences: Dethrace is under the GNU General Public License 3, BRender under the MIT licence; the package holds both
texts and a `THIRD-PARTY.txt` that names each part.

Credits: Dethrace is the work of Jeff Harris and the dethrace-labs contributors. Its MiSTer port is ItsDanik's
(<https://github.com/ItsDanik/Dethrace_MiSTer>); the port for the Pinedra GPU, on that, is WindyCityJess's.

This port was developed with the assistance of AI.

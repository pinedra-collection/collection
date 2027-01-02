# Beast Busters - Second Nightmare (Tourniquet's port)

SNK's and ADK's gun game for its Hyper Neo Geo 64, first released in 1998: the arcade game's own program, run on the
MiSTer's ARM, with the [Pinedra HyperNG64 core](../hng64core/) as the board's graphics hardware. The program and how
it starts are in [`hng64`](../hng64/), which the board's games share. This folder has what is this game's own.

| | |
|---|---|
| The set, by MAME 0.289's name | `bbust2`, "Beast Busters: Second Nightmare" |
| Players | 1 to 3 |
| The cabinet's controls | a gun a player, with trigger, pump and bomb button |

## This folder

| File | What |
|---|---|
| `run.sh` | Starts the shared program with this game |
| `prepare.sh` | Has the shared `roms.py` make the images from the player's set: after the install, and at a start without them |
| `buttons.txt` | The game's names for the buttons |
| `osd.txt` | The game's own lines in MiSTer's OSD |
| `build.sh` | Lays these files into `WORKDIR/bbust2-mister/` |

## The game data

The player's own: `bbust2.zip` and the BIOS set `hng64.zip`, in the game's data folder. A full set has both in the
first. The ROMs are known by their CRC-32 (`../hng64/roms.py` lists them). The images made from them lie beside them,
and so does `nvram.sav`, the board's memory with the settings and scores.

The BIOS is that of the export version, which has the game in English.

## The buttons

| Pinedra's button | Beast Busters - Second Nightmare |
|---|---|
| A | Trigger |
| B | Pump |
| X | Bomb |
| Y | Pause |
| Select | Coin |
| Start | Start |

## Limits

Light guns are untested, and so is the white border for a Sinden gun, which the core draws (Sinden border in the OSD).

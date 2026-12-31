# Xtreme Rally (Tourniquet's port)

SNK's rally game for its Hyper Neo Geo 64, first released in 1998: the arcade game's own program, run on the MiSTer's
ARM, with the [Pinedra HyperNG64 core](../hng64core/) as the board's graphics hardware. The program and how it starts
are in [`hng64`](../hng64/), which the board's games share. This folder has what is this game's own.

| | |
|---|---|
| The set, by MAME 0.289's name | `xrally`, "Xtreme Rally / Off Beat Racer!" |
| Players | 1 |
| The cabinet's controls | steering wheel, accelerator, brake, shifter, buttons for the view and the music |

## This folder

| File | What |
|---|---|
| `run.sh` | Starts the shared program with this game |
| `prepare.sh` | Has the shared `roms.py` make the images from the player's set: after the install, and at a start without them |
| `buttons.txt` | The game's names for the buttons |
| `osd.txt` | The game's own lines in MiSTer's OSD |
| `build.sh` | Lays these files into `WORKDIR/xrally-mister/` |

## The game data

The player's own: `xrally.zip` and the BIOS set `hng64.zip`, in the game's data folder. A full set has both in the
first. The ROMs are known by their CRC-32 (`../hng64/roms.py` lists them). The images made from them lie beside them,
and so does `nvram.sav`, the board's memory with the settings and scores.

The BIOS is that of the export version, which has the game in English.

## The buttons

| Pinedra's button | Xtreme Rally |
|---|---|
| A | Accelerate |
| B | Brake |
| X | View 1 |
| Y | Pause |
| L | Shift Down |
| R | Shift Up |
| Select | Coin |
| Start | Start |
| L2 | View 2 |
| R2 | BGM 1 |
| L3 | BGM 2 |

## Limits

Linked cabinets are not there. No race has been tried.

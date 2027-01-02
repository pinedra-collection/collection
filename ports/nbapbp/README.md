# NBA Play By Play (Tourniquet's port)

Konami's basketball game for its Hornet board (GX778), first released in 1998: the arcade game's own program,
run on the MiSTer's ARM, with the [Pinedra Hornet core](../hornetcore/) as the board's graphics hardware. The
program and how it starts are in [`hornet`](../hornet/), which the board's games share. This folder has what
is NBA Play By Play's own.

| | |
|---|---|
| The set, by MAME 0.289's name | `nbapbp`, "NBA Play By Play (ver UAB)" |
| Players | 2 of the cabinet's 4 |
| The cabinet's controls | 8-way joystick, 3 buttons |

## This folder

| File | What |
|---|---|
| `run.sh` | Starts the shared program with this game |
| `prepare.sh` | Has the shared `roms.py` make the images from the player's set: after the install, and at a start without them |
| `buttons.txt` | The game's names for the buttons |
| `osd.txt` | The game's own lines in MiSTer's OSD, for a core that takes them ([`hornet`](../hornet/)) |
| `build.sh` | Lays these files into `WORKDIR/nbapbp-mister/` |

## The game data

The player's own: `nbapbp.zip`, in the game's data folder. The ROMs are known by their CRC-32
(`../hornet/roms.py` lists them). The images made from them lie beside it, and so does `nvram.sav`, the
board's memory with the settings and scores.

The board's default memory, `nvram.bin`, comes from the program's folder and not from the zip ([`hornet`](../hornet/)).
If it asks for the clock at its first start, choose Service Mode in the OSD twice, then go up to Game mode in
the menu that follows and press Start.

## The buttons

| Pinedra's button | NBA Play By Play |
|---|---|
| A | Shoot |
| B | Pass |
| X | Block |
| Y | Pause |
| Select | Coin |
| Start | Start |

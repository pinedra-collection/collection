# Teraburst (ppriest's port)

Konami's gun shooter for its Hornet board (GX715), first released in 1998: the arcade game's own program, run
on the MiSTer's ARM, with the [Pinedra Hornet core](../hornetcore/) as the board's graphics hardware. The
program and how it starts are in [`hornet`](../hornet/), which the board's games share. This folder has what
is Teraburst's own.

| | |
|---|---|
| The set, by MAME 0.289's name | `terabrst`, "Teraburst (1998/07/17 ver UEL)" |
| Players | 1 or 2 |
| The cabinet's controls | a mounted gun with trigger and bomb button for each player |

## This folder

| File | What |
|---|---|
| `run.sh` | Starts the shared program with this game |
| `prepare.sh` | Has the shared `roms.py` make the images from the player's set: after the install, and at a start without them |
| `buttons.txt` | The game's names for the buttons |
| `build.sh` | Lays these files into `WORKDIR/teraburst-mister/` |

## The game data

The player's own: `terabrst.zip`, in the game's data folder. The ROMs are known by their CRC-32
(`../hornet/roms.py` lists them). The images made from them lie beside it, and so does `nvram.sav`, the
board's memory with the settings and scores.

The set's `nvram.bin` has no settings yet, so the game stops at its first start until the test switch is pressed.
At its first start it says RTC data error. Choose Service Mode in the OSD once.

## The buttons

| Pinedra's button | Teraburst |
|---|---|
| A | Trigger |
| B | Bomb |
| Y | Pause |
| Select | Coin |
| Start | Start |

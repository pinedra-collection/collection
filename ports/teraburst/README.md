# Teraburst (Tourniquet's port)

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
| `osd.txt` | The game's own lines in MiSTer's OSD, for a core that takes them ([`hornet`](../hornet/)) |
| `build.sh` | Lays these files into `WORKDIR/teraburst-mister/` |

## The game data

The player's own: `terabrst.zip`, in the game's data folder. The ROMs are known by their CRC-32
(`../hornet/roms.py` lists them). The images made from them lie beside it, and so does `nvram.sav`, the
board's memory with the settings and scores.

The board's default memory, `nvram.bin`, comes from the program's folder and not from the zip ([`hornet`](../hornet/)).
If it says RTC data error at its first start, choose Service Mode in the OSD once.

## The buttons

| Pinedra's button | Teraburst |
|---|---|
| A | Trigger |
| B | Bomb |
| Y | Pause |
| Select | Coin |
| Start | Start |

The D-pad and the left stick aim, for each player. A mouse aims too, for the first player unless the OSD says otherwise:
its left button is the trigger, its right one the bomb. The OSD's P1 stick and P2 stick lines say whether a stick aims,
is a D-pad, or is taken for one at its ends (Auto). Light guns are untested.

# The Pinedra SPEC VR2 core

The core for the games of the Dreamcast and the NAOMI arcade board whose own program runs on the MiSTer's ARM:
it takes the command words of those machines' graphics chip, the PowerVR2, where Pinedra GPU's core takes OpenGL's.
Such a game needs this core and no driver. In MiSTer's menu and OSD it is "Pinedra SPEC VR2".

- Its repository: <https://github.com/pinedra-collection/pinedra-gpu-spec-vr2>, with the specification, the RTL
  and a self-test for any board.
- The release this folder pins: `build.sh`'s tag and the SHA-256 of its zip. `VERSION` is the core's own version,
  which its OSD shows.

`build.sh WORKDIR` downloads that zip, checks it and takes the core file out as `WORKDIR/vr2core-mister/Pinedra SPEC
VR2.rbf`, for `/media/fat/pinedra/vr2core/` on the MiSTer. Nothing is compiled here.

The folder is shared by the core's titles (`ports/launcher/shared.txt`): the core reaches a player with the first
of them and not before. A title names it in `ports/launcher/cores.txt`'s fourth field and in Pinedra Collection's
`CORE_FILES`. The daemon asks the core for its interface level as it asks every core (the core says 20), writes the
picture's position and the held OSD lines into it and arms Quit to Pinedra Collection. It runs no GPU clock trial:
the core's own clock is an option in its OSD, 133 MHz without a saved choice.

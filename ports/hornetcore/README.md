# The Pinedra Hornet core

The core for the games of Konami's Hornet board: the board's graphics hardware in the FPGA. The board's own program
runs on the MiSTer's ARM ([`hornet`](../hornet/)) and gives the core its commands. No driver.

- Its repository: <https://github.com/pinedra-collection/pinedra-gpu-hornet>.
- The release this folder pins: `build.sh`'s tag and the SHA-256 of its zip, a beta. `VERSION` counts this folder's
  updates. The core has a version of its own, which the start animation shows.

`build.sh WORKDIR` downloads that zip, checks it and lays the core file into `WORKDIR/hornetcore-mister/Pinedra
Hornet.rbf`, with its licences, for `/media/fat/pinedra/hornetcore/` on the MiSTer. The core is not compiled here.

The folder is shared by the core's titles (`ports/launcher/shared.txt`): it reaches a player with the first of them.
A title names the core as `cores = [{ gpu = "hornet" }]`.

- It needs an SDRAM module.
- Its tag is `PHNT` and its interface level 22: the OSD has Quit to Pinedra Collection and the lines of a title's `osd.txt`.
- It stands on Pinedra GPU's framework, so Pinedra Collection's display settings reach it (0x48, 0x68, and the visible
  area at 0x8018 from the program): [`hornet`](../hornet/) has the list.
- This release has not run on a MiSTer yet: its makers checked it in simulation.
- Known fault of this release: when a row of the 3D picture comes late from memory, that picture can freeze until a reset.

# The Pinedra Hornet core

The core for the games of Konami's Hornet board: the board's graphics hardware in the FPGA. The board's own program
runs on the MiSTer's ARM ([`hornet`](../hornet/)) and gives the core its commands. No driver.

- Its repository: <https://github.com/pinedra-collection/pinedra-gpu-hornet>.
- The release this folder pins: `build.sh`'s tag and the SHA-256 of its zip, a beta. `VERSION` is the core's own
  version, which the start animation shows.

`build.sh WORKDIR` downloads that zip, checks it and lays the core file into `WORKDIR/hornetcore-mister/Pinedra
Hornet.rbf`, with its licences, for `/media/fat/pinedra/hornetcore/` on the MiSTer. The core is not compiled here.

The folder is shared by the core's titles (`ports/launcher/shared.txt`): it reaches a player with the first of them.
A title names the core as `cores = [{ gpu = "hornet" }]`.

- It needs an SDRAM module.
- Its tag is `PHNT` and its interface level 17: the OSD's Quit to Pinedra Collection works. A title's `osd.txt` needs
  level 22.
- It does not read the picture's position and flicker filter (0x48), and does not use the held analog video lines
  (0x68), so none of Pinedra Collection's display settings reach it. Its own OSD has Aspect ratio, Monitor Type (15 or
  24 kHz), the screen flips, Skip Post and Service Mode, which MiSTer keeps for each game.

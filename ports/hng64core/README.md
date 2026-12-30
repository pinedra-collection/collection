# The Pinedra HyperNG64 core

The core for the games of SNK's Hyper Neo Geo 64: the board's 2D and 3D graphics in the FPGA. The board's processors and
sound run on the MiSTer's ARM ([`hng64`](../hng64/)). No driver.

- Its repository: <https://github.com/pinedra-collection/pinedra-gpu-hng64>.
- The release this folder pins: `build.sh`'s tag and the SHA-256 of its zip, a beta. `VERSION` counts this folder's
  updates. The core has a version of its own, which the start animation shows.

`build.sh WORKDIR` downloads that zip, checks it and lays the core file into `WORKDIR/hng64core-mister/Pinedra
HyperNG64.rbf`, with its licences, for `/media/fat/pinedra/hng64core/` on the MiSTer. The core is not compiled here.

The folder is shared by the core's titles (`ports/launcher/shared.txt`): it reaches a player with the first of them.
A title names the core as `cores = [{ gpu = "hng64" }]`.

- It needs an SDRAM module of 32 MB or more.
- Its tag is `PH64` and its interface level 22: the OSD has Quit to Pinedra Collection and the lines of a title's `osd.txt`.
- It stands on Pinedra GPU's framework, so Pinedra Collection's display settings reach it (0x48 and 0x68):
  [`hng64`](../hng64/) has the list.
- Licences: GPL 3 or later. The triangle setup, span walker and span rasteriser come from SpinalVoodoo and stay under
  CERN-OHL-W-2.0. The release's `NOTICE.md` has the rest.
- By its release notes, how the OSD, HDMI and the analog output look has not been judged on a real screen.

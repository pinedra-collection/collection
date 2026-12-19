# Under Defeat (hust's port)

hust's port of G.Rev's 2005 NAOMI shooter: the arcade version's program turned back from its machine code into C
and built to run natively, without emulating the arcade board. On the MiSTer it runs on the ARM and draws through
the Pinedra driver. hust maintains it and releases it on archive.org, and Pinedra Collection offers its MiSTer
package as released, the same way as hust's Ikaruga (`ports/ikaruga/README.md`). Nothing of it is built, changed or
carried here.

## Upstream

- <https://archive.org/details/underdefeat-mister>, by hust. Licence: AGPL 3.
- The release Pinedra Collection installs: `VERSION` here (0.2.2), its MiSTer package
  `underdefeat-mister-VERSION.tar.gz` from that item, pinned by its SHA-256 in `build.sh`.

## Building

`build.sh WORKDIR` (or `./build.sh work underdefeat` from the repository's top) downloads the release's package
from the archive.org item and checks it against the pinned SHA-256. Out: `WORKDIR/underdefeat-mister/` with
`VERSION` and `source.txt` (`URL SHA256 SIZE`), for `/media/fat/pinedra/underdefeat/` on the MiSTer.

## How Pinedra Collection installs and starts it

As Ikaruga: Pinedra Collection downloads the package `source.txt` names and runs the setup inside it
(`Scripts/underdefeat_setup.sh`, `UNDERDEFEAT_FAT` for test trees), which installs `/media/fat/MiSTer_UNDERDEFEAT`,
the game in `/media/fat/games/underdefeat`, a menu entry under `_Other` and the section `[Under Defeat Pinedra]` in
`MiSTer.ini`. The shortcut loads Pinedra's core as "Under Defeat Pinedra"; the port's main program starts the game.
Its page has Analog video; the game's own options are in the core's OSD. A newer release, named by the item's
`latest.txt` as Ikaruga's is, shows Update on its page.

## The game data

The player's own: the arcade game's GD-ROM as MAME's `undefeat` set has it, `gdl-0035.chd` and `undefeat.zip`
(the DIMM board's PIC, `317-5117-jpn.pic`, and the NAOMI's BIOS and default settings EEPROM for the boot through
the BIOS), in `games/underdefeat/roms/undefeat/`. The game's first start unpacks the GD-ROM into
`games/underdefeat/data/` beside it.

## Credits

The port and its MiSTer package are hust's work; report problems with the game itself to hust.

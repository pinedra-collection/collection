# Resident Evil Code: Veronica X (gibletto's port)

<https://github.com/gibletto/recvx-decomp>. The port is built and released there. Pinedra Collection downloads the
pinned release and unpacks it into `pinedra/cvx/port`.

| File | What |
|---|---|
| `VERSION` | The release's version |
| `build.sh` | The SHA-256 pinned for the release's package |
| `run.sh` | The start script |
| `osd.txt` | Texture filtering, frame rate and dithering in MiSTer's OSD |
| `buttons.txt` | Button names for MiSTer's Define buttons |
| `install_test.sh` | Test of the install rules |

## The game data

A US PS2 disc image (SLUS-20184) in `games/pinedra/cvx/`: `.iso` or `.bin`, 1,883,996,160 bytes, or `.chd`. The
install checks the size of an `.iso` or `.bin` and the name of a `.chd` (Veronica X), and the game checks for
`SLUS_201.84` on the disc. Other releases don't work. Saves: `games/pinedra/cvx/save/`.

A CHD loads slower than an `.iso`. Zstandard is the faster kind: `chdman createdvd -i cvx.iso -o cvx.chd -c zstd`.
CHDs that need a parent don't work.

Licence: MIT for the decompilation, recvx-decomp (<https://github.com/AshfordFamily/recvx-decomp>) by fmil95 and
contributors.

# Star Wars X-Wing on MiSTer

One OpenXW launcher runs the 1993 floppy edition with B-Wing, the 1994
Collector's CD-ROM and the 1998 Windows edition. Install any combination
from your own game files. This port includes no game data.

Fresh installs start with Modern and all seven effects enabled. OpenXW
prefers 1998, then 1994, then 1993, depending on the data installed.
An existing `user/config.yaml` keeps its previous choices.

## Installation

A keyboard is required to type your pilot name on first launch. Some
flight commands also need a keyboard unless you rebind them to a pad.

**Music in flight requires the 1993 or 1994 edition**, even when flying
with the 1998 engine. The 1998 edition alone still has sound effects
and menu audio.

Collection can unpack GOG's 1998 Windows installer directly. Put
`setup_star_warstm_x-wing_(1998)_1.0_(46351).exe` or the 1994 CD's
`game.gog` (89,526,528 bytes) in `pinedra/install/`. For the 1993
edition or already extracted files, use the year folders below.
Extract macOS `.pkg` installers on a computer first.

Use copies of the game files because **Install game files** moves matching
files out of the staging area. Keep the year folders separate.

| Folder | Contents |
| --- | --- |
| `1993/` | Complete B-Wing installation with RESOURCE, CP, MISSION, XID files, fonts and VGA.PAC |
| `1994/` | GOG game.gog (89,526,528 bytes) or extracted CD files with RESOURCE, CP, MISSION, CLASSIC, fonts, XID files and VGA.PAC |
| `1998/` | IVFiles, X-Wing Data and XWINGCD from the installed game |

Select **Star Wars - X-Wing → Install game files** in Collection. Repeat
to add another edition. All three take about 262 MB together. For a manual
installation, place the same year folders under `games/pinedra/openxw/`.
If a USB copy stops early, reconnect the drive and repeat **Install game files**.
A complete 1994 image can replace a truncated `game.gog` on retry.
Keep pilots and settings in the shared `user/` folder there. Check detected
editions with `bash /media/fat/pinedra/openxw/run.sh --check-installation`.

## Controls and graphics

**Select/Back** or **F11** opens settings. Use L1/R1 or Tab for pages.
Esc or Select saves and closes. If saving fails, Enter or A confirms
returning to play or exiting without saving. Esc lets you keep editing.
OpenXW writes pilot updates to a temporary file before replacing the
previous pilot. Keep a backup of your `user/` folder.

Start pauses flight. On **Pad** choose the
axes, inversion and dead zones, then scroll past Restore pad defaults to
rebind actions. Pitch inversion applies only in flight.

**Video → Filter on 2D assets** smooths both DOS and Windows rooms
and cockpits. It defaults to On. Switch it off for sharper pixel edges.
Classic scales the whole flight image together. Modern filters cockpit
art separately. OpenXW Settings and pointers stay sharp in both modes.

* **Game → Flight engine** cycles through installed editions. A selected
  mission retains its edition until the next mission selection.
* **Video → Lasers** defaults to Cool in Modern for
  white cores and tapered red, green or blue ion trails in all three
  editions. Weapon lighting works independently.
* **Video → 3D mipmaps** defaults to Fast for Modern 1998 flight. Choose
  Smooth to blend levels or Pinedra to follow the system setting.
* **Video → Renderer** saves Classic or Modern for all editions.
  Tab toggles temporarily during flight.
* **Video → Output resolution** offers 640 × 480, 720 × 540, 800 × 600,
  960 × 720, 1280 × 960 and 1440 × 1080 (experimental). Fresh Collection installs start at 640 × 480. The standalone default is 960 × 720.
  Close settings to apply the new size in the current flight or room. OpenXW keeps
  a 4:3 view at every size. To reset a saved mode for a CRT, choose
  **Resolution → 640 × 480** in Collection before launching. The game
  and Collection share this setting. Choose 1280 × 960 in the game.
* **Show FPS** in Collection turns on the Pinedra frame counter.
  A stationary cursor can leave the counter near the room's animation
  rate. OpenXW checks input between animation frames and skips identical
  images. Moving the pointer reuses the room texture.
* **Video → Renderer → Modern** unlocks six independent switches
  for cockpit smoothing, exhaust halos, weapon lighting, hull highlights,
  star halos and the hyperspace tunnel. They start on and save across
  all three editions. Classic bypasses them and keeps your choices.
  In 1998, estimated nozzle positions can leave some exhaust halos offset.
* **Classic** renders the original 320 × 200 DOS or 640 × 480 Windows scene.
  **Modern** draws 3D at the selected size using Pinedra fixed-function GL.
  Both use the edition's original cockpit artwork.
  DOS Modern retains the cockpit and uploads instrument changes in small
  patches. Sky and non-overlapping spans skip the full DOS visibility
  pass. Overlaps, clipped edges and complex rows retain DOS ordering.
  Some geometry still uses VGA and small seams can occur. Desktop shader
  effects are unavailable.
* The MiSTer build caches asset lookups across all three editions. DOS
  Modern clears face data only for objects used in the current sweep.
  Modern 1998 skips stars safely behind opaque cockpit artwork. A new
  view first draws all stars until its coverage mask is available.
  The 1998 Modern cockpit uses the same `cockpit_mesh.h` as OpenTIE.
  Each base upload groups visible 16×16 tiles into a single draw,
  leaving transparent windshield areas untouched. A one-texel margin
  protects bilinear edges. Dense or fragmented masks use the original
  full rectangle. Instruments keep their separate patch updates.
* All three editions default to **Game → Flight update rate → Unlocked**.
  The setting survives edition changes. Select **Native** for the original
  cadence. If an earlier profile saved Native, select Unlocked once before
  choosing your next mission. The current mission keeps its timing.
  A DOS installation supplies adaptive AdLib music. Some floppy
  sound effects are missing. External MIDI is currently unavailable.

Modern 1998 preserves each star's fractional position until the final
output pixel. The optional halo follows a stable subset of star IDs
and uses the original brightness. DOS retains its palette selection and
shares the indexed halo geometry. Classic keeps the original pixel grid.

Modern 1998 draws matching full-bright lights and opaque surfaces in
one pass using both Pinedra texture units. Filtered lamp edges blend into
the shaded surface. Unmatched draws and Classic retain the DX5 path.
The material hooks in `material.cmake`, `material_pair.h` and `material_gl.h`
are shared with the OpenTIE port and shipped here for independent builds.

## Build and verification

The standalone copy of `star_batch.h` comes from OpenTIE's MiSTer port.
When developing both ports, use its `scripts/sync-stars.sh --check` with
Bash to check for drift. OpenXW builds without an OpenTIE checkout.

From Collection run `PND_NO_COLLECTION=1 bash build.sh /tmp/xw-work openxw`.
The title goes in `/tmp/xw-work/openxw-mister/`. Config and the launcher
supply discovery and the single shortcut. The recipe exports the
[engine fork](https://github.com/asturur/OpenXW), Aeron, Landru, iMUSE and
SDL 3.4.0 at the commits in [versions.sh](versions.sh). The ARM build runs
offline. SDL3 supplies internal services with its symbols hidden from
the runtime SDL2 library. The port sends stereo audio at 48 kHz.

For menu diagnostics, launch with `XW_STATS=1`. Every three seconds
the log reports input polls, room frames, texture uploads, cursor moves,
swaps and idle ticks per second. Compare a stationary pointer with
continuous motion in the same scene.

The [port repository](https://github.com/asturur/openxw-mister/tree/codex/openxw-gl98)
contains the standalone package, source backup, capture tests and board
measurements. The standalone install uses a separate openxw-gl98 folder.

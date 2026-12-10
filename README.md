# Wolfenstein 3D and Spear of Destiny for the GameCube

A GameCube port of [Intenseflow](https://github.com/fabiangreffrath/intenseflow), the successor of Wolf4SDL
(upstream commit `73777a6a70399274965a75b07ff15ebc3a67ab79`). Two programs: `wolf3d.dol` and `spear.dol`.

**No game files are included. You need your own copy of the game.**

## What the GameCube version adds
- **Twin stick controls** in the style of modern shooters (default), next to the classic layout.
- **L to run**, analogue movement and an adjustable turn speed (1-5).
- Weapon selection on the D-pad, a quick knife button and **controller rumble** when you fire or get hit.
- **High resolution** 640x400 (original: 320x200), running at 60 fps.
- Video options: smooth scaling, scanlines, CRT look, crosshair, FPS counter.
- **240p output** for CRTs (new, not yet tested on a CRT).
- Big-endian support for the data files, savegames and settings kept on the SD card.

## Install
Put the folders from the release zip on the root of the SD card and add your own data files:

| Game | Folder | Your files |
|---|---|---|
| Wolfenstein 3D | `apps/wolf3d/` | `*.WL6` (Steam version: folder `base/`) |
| Spear of Destiny | `apps/spear/` | `*.SOD` (Steam version: folder `base/m1/`) |

Start `default.dol` in that folder from Swiss or your loader. Shareware data has not been tested.

## Controls (any controller port)
Twin stick (default):

| Input | Action |
|---|---|
| Control Stick | move and strafe |
| C Stick | turn |
| R | fire |
| L (hold) | run |
| A | open doors and secret walls |
| Y / X | next / previous weapon |
| B | knife and back |
| D-pad | up knife, right pistol, down machine gun, left chain gun |
| START | menu |

Classic: stick or D-pad move and turn, A fire, B open, X run, L/R strafe, Y/Z next/previous weapon.

Menus: A select / yes, B back / no. Text entry: D-pad picks letters, A confirm, B cancel, X delete.

## Options (menu "Control")
Twin Stick Controls, Turn Speed, Always Run, Crosshair, High Res (takes effect after a restart), Smooth Scaling,
Scanlines, CRT Look, Rumble, Show FPS, Video.

### Video: 480i / 240p
Press A on **Video** to cycle; the picture switches at once.

| Setting | Picture |
|---|---|
| `480i` | default |
| `240p` | fills the 4:3 screen; the 200 game lines are stretched to 240, so some are doubled |
| `240p 1:1` | one scanline per game line, with black bars above and below (picture looks a bit flatter) |

In 240p the Scanlines option does nothing (the CRT draws its own), and High Res loses its extra vertical detail.
No picture after switching? Delete `gc.cfg` in the game folder to get 480i back.

## Notes
- Savegames from the PC version cannot be used (different byte order).
- `wolf3d.log` in the game folder lists the startup steps; fatal errors stay on screen.

## Building
Docker or podman with the `ghcr.io/extremscorner/libogc2` image:

    ./build.sh            # wolf3d.dol and spear.dol
    ./deploy.sh /path/to/sd

Own code is in `src/`; changes to the engine in `wolf4sdl/` are marked `GAMECUBE_PORT`.

## Licence
Wolfenstein 3D and Intenseflow source: GPL-2 or the id licence (`wolf4sdl/license-*.txt`). Sound chip emulation:
DBOPL from DOSBox (`src/opl/`, GPL-2 or later); this build is distributed under the GPL-2.

Not affiliated with Nintendo, id Software, Bethesda or ZeniMax. Wolfenstein and Spear of Destiny are their trademarks.

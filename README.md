# Sprint, Jump, Mantle in Pegassi Towers Residence safehouse

Version 1.0.0 · single-player GTA VI mod · MIT licensed

In the Pegassi Towers Residence safehouse the game normally blocks sprinting, jumping and
mantling. This mod lifts those limits so you move the same way you do on the street:

- **Sprint** (stamina drains as normal) in the lobby and the penthouse
- **Jump**, including off the balconies
- **Mantle** / climb over countertops and the shorter balcony railings

It covers both Pegassi Towers: your home tower (lobby and penthouse) and the south tower.
Everywhere else the game is unchanged.

## Requirements

- GTA VI, Xbox Series build **1.0.2.1**, running under VODKA
- **ViceHook** (the `.asi` plugin loader)

The mod checks the game's code before changing anything. On any other game build it stays
idle and changes nothing (`freemove.log` says so).

## Install

1. Download `freemove.asi` from the Releases page (or build it, below).
2. Copy `freemove.asi` and `freemove.ini` into your ViceHook mods folder (the folder that
   already holds your other `.asi` files).
3. Start the game.

To uninstall, delete `freemove.asi`, `freemove.ini` and `freemove.log`.

## Controls

| Key | Action |
| --- | --- |
| F6 | Turn the mod on/off (on by default) |
| Ctrl+F6 | Write your current position to `freemove.log` (for adding zones) |

The key can be changed in `freemove.ini` (`ToggleKey`).

## Adding another building

The mod only acts inside the zone boxes in `freemove.ini`:

```ini
[Zones]
Zone1 = -45 -1015 -5 60 -880 300 ; Pegassi Towers (home)
Zone2 = 20 -1100 -5 100 -1025 300 ; Pegassi Towers (south)
```

Each line is `minX minY minZ maxX maxY maxZ ; name`. Stand in a building, press Ctrl+F6, read
the positions in `freemove.log`, and add a box around them as `Zone3`, `Zone4`, and so on.

## Known limits

- Some tall balcony railings can't be mantled; the game marks them as not climbable.
- Made and tested for the two Pegassi Towers only.

## Build

With MinGW-w64 (Linux, WSL or MSYS2):

```sh
./build.sh
# or
x86_64-w64-mingw32-g++ -std=c++17 -O2 -shared -static -s -o freemove.asi src/freemove.cpp -lwinmm
```

## How it works

Inside a zone the mod, for your character only:

- gives the movement-settings record street values (the record the game rebuilds every frame
  from placed map volumes)
- keeps the street movement profile and the street locomotion tuning (the tower's own tuning
  caps the move speed below sprint)
- opens the game's "inside an interior" checks for sprint, jump and mantle
- hides the penthouse map zones (component type 0xA3) that cap sprint

It changes nothing on disk and nothing outside the zones, and every hook checks the game's
bytes first. The comments at the top of `src/freemove.cpp` record each step and the game
addresses involved.

## Changelog

- **1.0.0**: First release. Sprint, jump and mantle in the Pegassi Towers lobby and penthouse
  and in the south tower; works after loading a save; F6 toggle.

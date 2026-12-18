# Sprint, Jump, Mantle in Pegassi Towers Residence safehouse

Version 1.1.3 · single-player GTA VI mod · MIT licensed

In the Pegassi Towers Residence safehouse the game normally blocks sprinting, jumping and
mantling. This mod lifts those limits so you move the same way you do on the street:

- **Sprint** (stamina drains as normal) in the lobby and the penthouse
- **Jump**, including off the balconies
- **Mantle** / climb over countertops and the shorter balcony railings
- **Weapons**: the weapon wheel works in your home tower too (can be turned off with `Weapons = 0`)

It covers both Pegassi Towers: your home tower (lobby and penthouse) and the south tower.
Everywhere else the game is unchanged.

## Requirements

- GTA VI, Xbox Series build **1.0.2.1**, running under VODKA
- **ViceHook** (the `.asi` plugin loader)

The mod checks the game's code before changing anything. On any other game build it stays
idle and changes nothing (`SprintJumpMantle.log` says so).

## Install

1. Download the zip from the Releases page (or build `SprintJumpMantle.asi`, below).
2. Copy `SprintJumpMantle.asi` and `SprintJumpMantle.ini` into your ViceHook mods folder (the folder that
   already holds your other `.asi` files).
3. Start the game.

Upgrading from 1.0.0 or 1.1.2: delete the old `freemove.asi`. Your old `freemove.ini` is copied to
`SprintJumpMantle.ini` on the first start, so your settings carry over; you can delete
`freemove.ini` and `freemove.log` afterwards.

To uninstall, delete `SprintJumpMantle.asi`, `SprintJumpMantle.ini` and `SprintJumpMantle.log`.

## Controls

| Key | Action |
| --- | --- |
| F6 | Turn the mod on/off (on by default) |
| Ctrl+F6 | Write your current position to `SprintJumpMantle.log` (for adding zones) |

The key can be changed in `SprintJumpMantle.ini` (`ToggleKey`).

## Settings (`SprintJumpMantle.ini`)

| Setting | Default | Meaning |
| --- | --- | --- |
| `Enabled` | 1 | Mod on at start |
| `ToggleKey` | 0x75 (F6) | On/off key |
| `Settings` | mask | `mask` lifts only the movement limits; `street` copies the street's whole movement settings (1.0 behaviour) |
| `Weapons` | 1 | Also allow weapons in the zones |
| `Notifications` | 1 | On-screen messages |

## Adding another building

The mod only acts inside the zone boxes in `SprintJumpMantle.ini`:

```ini
[Zones]
Zone1 = -55 -1015 -5 60 -880 300 ; Pegassi Towers (home)
Zone2 = 20 -1100 -5 100 -1025 300 ; Pegassi Towers (south)
```

Each line is `minX minY minZ maxX maxY maxZ ; name`. Stand in a building, press Ctrl+F6, read
the positions in `SprintJumpMantle.log`, and add a box around them as `Zone3`, `Zone4`, and so on.

## Known limits

- Some tall balcony railings can't be mantled; the game marks them as not climbable.
- Gear Show/Hide (parachute, body armor) is still greyed out inside the home tower; the game
  decides that separately and this version does not change it.
- Made and tested for the two Pegassi Towers only.

## Build

With MinGW-w64 (Linux, WSL or MSYS2):

```sh
./build.sh
# or
x86_64-w64-mingw32-g++ -std=c++17 -O2 -shared -static -s -o SprintJumpMantle.asi src/SprintJumpMantle.cpp -lwinmm
```

## How it works

Inside a zone the mod, for your character only:

- clears the movement-limit bits of the movement-settings record (the record the game rebuilds
  every frame from placed map volumes) and the motion flags mirrored from it
- with `Weapons = 1`, hides the home tower's movement-rule volumes (component type 0x8C) from the
  game's volume lookup, which also lifts its no-weapons rule
- keeps the street movement profile and the street locomotion tuning (the tower's own tuning
  caps the move speed below sprint)
- opens the game's "inside an interior" checks for sprint, jump and mantle
- hides the penthouse map zones (component type 0xA3) that cap sprint
- clears a scripted walk-speed cap if one is set

It changes nothing on disk and nothing outside the zones. Every hook checks the game's bytes
first, leaves a site alone if it looks hooked by another mod, and puts the original bytes back if
a loader unloads the plugin. The comments at the top of `src/SprintJumpMantle.cpp` record each step and the game
addresses involved.

## Credits

The movement-bit masks, the motion-flag mask and the scripted walk-cap fields follow what the
VIper Safehouses mod (GPL-3.0, github.com/viper-mods/mod-safehouses) documents for its Sprint
Indoors feature. This mod's code is its own.

## Changelog

- **1.1.3**: Renamed for easier finding: the plugin is `SprintJumpMantle.asi`, the settings file
  `SprintJumpMantle.ini` and the log `SprintJumpMantle.log`. An existing `freemove.ini` is copied over on
  the first start. No change in behaviour.

- **1.1.2**: Weapons allowed in the home tower (`Weapons` setting);
  only the movement bits are cleared now (`Settings = mask`; `street` keeps the 1.0 behaviour);
  scripted walk-speed cap cleared; home tower zone 10 m wider at the front doors; patch sites
  that look hooked by another mod are left alone; patches are undone if the plugin is unloaded.

- **1.0.0**: First release. Sprint, jump and mantle in the Pegassi Towers lobby and penthouse
  and in the south tower; works after loading a save; F6 toggle.

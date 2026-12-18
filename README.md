# SprintJumpMantle 1.2.0 · Pegassi Towers

Use the original **LB → Gear** wheel in the home tower lobby and penthouse. Choose **Show** or **Hide** for Parachute and Body Armor, or **Put on** and **Take off** for the Bandana. No extra hotkeys or setup.

This single-player GTA VI package includes two independent ViceHook plugins.

- **GearLight.asi** enables the gear controls in the home lobby and penthouse, including balcony areas where the game can report an outdoor location.
- **SprintJumpMantle.asi** keeps the movement and weapon features from 1.1.3. Sprint with normal stamina drain, jump off balconies and climb counters and shorter railings in both Pegassi Towers. The weapon wheel also works in the home tower.

## Requirements

- GTA VI, Xbox Series build **1.0.2.1** running under VODKA, single player only.
- [ViceHook](https://github.com/0x000NULL/vicehook) with controller support (`getPadState`). Tested with 0.11.0 and an Xbox-style controller. SixCore is optional and only used for development.

## Install or upgrade

1. Close the game. Download **SprintJumpMantle-1.2.0.zip** from [Releases](https://github.com/timmyty/pegassi-towers-free-movement/releases).
2. Copy the files **inside** the ZIP's `mods` folder into your ViceHook mods folder. Use the upgrade instructions below if you already have the mod.
3. Start the game normally. Hold LB, select Gear and use the usual on-screen prompts. Avoid Insert to reload, which can hang the game on the tested setup.

| Existing installation | What to copy |
| --- | --- |
| 1.1.3 | Add only `GearLight.asi`. Keep your movement plugin and settings. |
| 1.0.0 or 1.1.2 | Move `freemove.asi` out of the mods folder. Copy both new ASIs. Leave your old `freemove.ini` in place and skip the new INI so the movement plugin can migrate your settings. |
| Earlier GearLight test | Replace `GearLight.asi`. Keep only one active copy. |
| Gear controls only | Copy just `GearLight.asi`. |

To disable GearLight, close the game and move `GearLight.asi` out of the mods folder. To uninstall the full package, also remove `SprintJumpMantle.asi`. You can keep your INI for later. Both plugins write logs next to their ASIs.

## Controls

| Input | Action |
| --- | --- |
| Hold LB → Gear | Use the game's gear actions in the home tower |
| F6 | Toggle movement and weapons only |
| Ctrl+F6 | Write your position to `SprintJumpMantle.log` for adding zones |

Change F6 with `ToggleKey` in `SprintJumpMantle.ini`. GearLight works independently of that key and the movement INI.

## Settings (`SprintJumpMantle.ini`)

| Setting | Default | Meaning |
| --- | --- | --- |
| `Enabled` | 1 | Mod on at start |
| `ToggleKey` | 0x75 (F6) | On/off key |
| `Settings` | mask | `mask` lifts only the movement limits; `street` copies the street's whole movement settings (1.0 behaviour) |
| `Weapons` | 1 | Also allow weapons in the zones |
| `Notifications` | 1 | On-screen messages |

## Adding another building

Custom zones apply only to movement and weapons. Edit the zone boxes in `SprintJumpMantle.ini`:

```ini
[Zones]
Zone1 = -55 -1015 -5 60 -880 300 ; Pegassi Towers (home)
Zone2 = 20 -1100 -5 100 -1025 300 ; Pegassi Towers (south)
```

Each line is `minX minY minZ maxX maxY maxZ ; name`. Stand in a building, press Ctrl+F6, read
the positions in `SprintJumpMantle.log`, and add a box around them as `Zone3`, `Zone4`, and so on.

## Known limits

- GearLight detects a held LB, which can also open other wheel pages. It leaves item ownership and other game requirements in place.
- The home penthouse has a position-based fallback for locations that report interior zero. It can include nearby open air at penthouse height. It excludes the street below.
- Some tall railings are marked as unclimbable by the game.
- Use the listed game build. Only the movement plugin checks the executable version before applying its changes.

## Build

Run `./build.sh` with MinGW-w64 to build the unchanged SprintJumpMantle 1.1.3 movement component.

For GearLight, open an x64 Visual Studio Developer Command Prompt with C++17 support. Point the build script at the ViceHook SDK directory containing `inc` and `lib`.

```bat
build-gear.cmd "C:\path\to\vicehook-sdk"
```

The command runs the offline tests and builds `build\GearLight.asi`. The tests exercise location detection, LB timing, player changes, retries and the clear/restore calls. They do not launch the game.

## How it works

GearLight temporarily removes two home tower restrictions after LB has been held for 140 ms. The original wheel handles the actual actions. If the player stays in the same location, the plugin requests restoration 600 ms after release. On exit, the game handles cleanup. `GearLight.log` records the detected location and requests. The tested build identifies itself as `Light27`.

The movement plugin makes the following changes for your character inside a configured zone.

- clears the movement-limit bits of the movement-settings record (the record the game rebuilds
  every frame from placed map volumes) and the motion flags mirrored from it
- with `Weapons = 1`, hides the home tower's movement-rule volumes (component type 0x8C) from the
  game's volume lookup, which also lifts its no-weapons rule
- keeps the street movement profile and the street locomotion tuning (the tower's own tuning
  caps the move speed below sprint)
- opens the game's "inside an interior" checks for sprint, jump and mantle
- hides the penthouse map zones (component type 0xA3) that cap sprint
- clears a scripted walk-speed cap if one is set

See [the movement source](src/SprintJumpMantle.cpp) and [GearLight source](src/GearLight.cpp) for implementation details.

## Credits

Thanks to [ViceHook](https://github.com/0x000NULL/vicehook) for the plugin SDK and [SixCore](https://gta6-mods.io/mods/sixcore) for the native traces used to identify the Gear restrictions.

The movement-bit masks, the motion-flag mask and the scripted walk-cap fields follow what the
VIper Safehouses mod (GPL-3.0, github.com/viper-mods/mod-safehouses) documents for its Sprint
Indoors feature. This mod's code is its own.

## Changelog

- **1.2.0** adds GearLight for Parachute, Body Armor and Bandana in the home lobby and penthouse. Includes a balcony location fallback and supports controller input while the game remains visible behind another window. The movement component is unchanged.

- **1.1.3**: Renamed for easier finding: the plugin is `SprintJumpMantle.asi`, the settings file
  `SprintJumpMantle.ini` and the log `SprintJumpMantle.log`. An existing `freemove.ini` is copied over on
  the first start. No change in behaviour.

- **1.1.2**: Weapons allowed in the home tower (`Weapons` setting);
  only the movement bits are cleared now (`Settings = mask`; `street` keeps the 1.0 behaviour);
  scripted walk-speed cap cleared; home tower zone 10 m wider at the front doors; patch sites
  that look hooked by another mod are left alone; patches are undone if the plugin is unloaded.

- **1.0.0**: First release. Sprint, jump and mantle in the Pegassi Towers lobby and penthouse
  and in the south tower; works after loading a save; F6 toggle.

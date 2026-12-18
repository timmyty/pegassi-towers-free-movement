# SprintJumpMantle 1.2.0 — Gear and Weapons Unlocked at the Pegassi Towers Safehouse

Unlock gear and weapons in the Pegassi Towers safehouse lobby and penthouse. Hold **LB** to use the original weapon wheel or switch to **Gear** to show or hide your Parachute and Body Armor, or put on and take off your Bandana. You still need to own the items.

Sprint, jump and mantle in both Pegassi Towers. Jump off the balcony, climb counters and vault shorter railings. Some tall railings remain unclimbable.

**Requires [ViceHook](https://github.com/0x000NULL/vicehook) with controller support.** This ASI uses ViceHook. VISE and SixCore are not required. Tested with ViceHook 0.11.0, an Xbox-style controller and single-player GTA VI Xbox Series build 1.0.2.1 under VODKA.

## What's new in 1.2.0

- Gear controls are now built into `SprintJumpMantle.asi`, including on the home penthouse balconies. No separate GearLight download or extra hotkeys.
- **F6** toggles the entire mod and restores the movement limits when disabled.
- Gear and weapons default to on. Set `Gear = 0` or `Weapons = 0` under `[General]` in `SprintJumpMantle.ini` to disable either feature.

## Install or upgrade

1. Close the game. Download **SprintJumpMantle-1.2.0.zip**.
2. For a fresh install, copy the contents of the ZIP's `mods` folder into your ViceHook mods folder. For an upgrade, replace **SprintJumpMantle.asi** and keep your existing INI.
3. Move any old `GearLight.asi` or `freemove.asi` out of the mods folder. If you only have `freemove.ini`, leave it in place and skip the bundled INI so your settings migrate.
4. Start the game normally. Avoid reloading with Insert, which can hang the game on the tested setup.

## Controls

| Input | Action |
| --- | --- |
| Hold LB → Gear | Use the game's gear actions in the home tower |
| F6 | Toggle movement, weapons and gear together |
| Ctrl+F6 | Write your position to `SprintJumpMantle.log` for adding zones |

Change F6 with `ToggleKey` in `SprintJumpMantle.ini`.

## Settings (`SprintJumpMantle.ini`)

| Setting | Default | Meaning |
| --- | --- | --- |
| `Enabled` | 1 | Mod on at start |
| `ToggleKey` | 0x75 (F6) | On/off key |
| `Settings` | mask | `mask` lifts only the movement limits; `street` copies the street's whole movement settings (1.0 behaviour) |
| `Weapons` | 1 | Also allow weapons in the zones |
| `Gear` | 1 | Enable gear actions in the home tower |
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

- The gear feature detects a held LB, which can also open other wheel pages. It leaves item ownership and other game requirements in place.
- The home penthouse has a position-based fallback for locations that report interior zero. It can include nearby open air at penthouse height. It excludes the street below.
- Some tall railings are marked as unclimbable by the game.
- Use the listed game build. The tested ASI identifies itself as 1.2.0 local F6-2 in the log.

## Build

Run `build.cmd` from an x64 Visual Studio Developer Command Prompt with C++17 support. It runs the offline gear, ViceHook integration and movement restoration tests before building `build\SprintJumpMantle.asi`.

## How it works

[Gear controls](src/Gear.h) temporarily lift two home tower restrictions while you hold LB. The game handles the wheel and checks which items you own.

The plugin makes the following changes for your character inside a configured zone.

- clears the movement-limit bits of the movement-settings record (the record the game rebuilds
  every frame from placed map volumes) and the motion flags mirrored from it
- with `Weapons = 1`, hides the home tower's movement-rule volumes (component type 0x8C) from the
  game's volume lookup, which also lifts its no-weapons rule
- keeps the street movement profile and the street locomotion tuning (the tower's own tuning
  caps the move speed below sprint)
- opens the game's "inside an interior" checks for sprint, jump and mantle
- hides the penthouse map zones (component type 0xA3) that cap sprint
- clears a scripted walk-speed cap if one is set

See [the movement source](src/SprintJumpMantle.cpp) and [gear source](src/Gear.h) for implementation details.

## Credits

Thanks to [ViceHook](https://github.com/0x000NULL/vicehook) for the plugin SDK and [SixCore](https://gta6-mods.io/mods/sixcore) for the native traces used to identify the Gear restrictions.

The movement-bit masks, the motion-flag mask and the scripted walk-cap fields follow what the
VIper Safehouses mod (GPL-3.0, github.com/viper-mods/mod-safehouses) documents for its Sprint
Indoors feature. This mod's code is its own.

## Changelog

- **1.2.0** combines gear, weapons and movement in one ViceHook ASI. F6 now restores penthouse movement limits when toggled off.

- **1.1.3**: Renamed for easier finding: the plugin is `SprintJumpMantle.asi`, the settings file
  `SprintJumpMantle.ini` and the log `SprintJumpMantle.log`. An existing `freemove.ini` is copied over on
  the first start. No change in behaviour.

- **1.1.2**: Weapons allowed in the home tower (`Weapons` setting);
  only the movement bits are cleared now (`Settings = mask`; `street` keeps the 1.0 behaviour);
  scripted walk-speed cap cleared; home tower zone 10 m wider at the front doors; patch sites
  that look hooked by another mod are left alone; patches are undone if the plugin is unloaded.

- **1.0.0**: First release. Sprint, jump and mantle in the Pegassi Towers lobby and penthouse
  and in the south tower; works after loading a save; F6 toggle.

# SprintJumpMantle 1.3.0 for VISE: Sprint, Jump, Mantle, Weapons and Gear in the Pegassi Towers safehouse

Your Pegassi Towers Residence safehouse normally slows you to a walk, blocks jumping and climbing,
greys out the weapon wheel and greys out your gear. SprintJumpMantle lifts those limits so you
move and gear up the same way you do on the street:

- **Sprint** in the lobby and the penthouse (stamina drains as normal)
- **Jump**, including off the balconies
- **Mantle** over countertops and the shorter balcony railings
- **Weapons**: the weapon wheel works in your home tower too
- **Gear**: in your home lobby and penthouse (balconies included) the LB → Gear page is lit:
  **Show / Hide** your Parachute and Body Armor, **Put on / Take off** your Bandana. You still
  need to own the items; the game's own wheel and actions do the rest.

It covers both Pegassi Towers: your home tower (lobby and penthouse) and the south tower
(movement and weapons). Everywhere else the game is unchanged. Single player only.

**1.3.0 is a native [VISE](https://github.com/letilav0/VISE) plugin.** It no longer needs ViceHook.

## Requirements

- GTA VI, Xbox Series build **1.0.2.1**, running under VODKA
- **[VISE 0.8.0](https://github.com/letilav0/VISE/releases/tag/v0.8.0)** (Windows x64 runner bundle)
- Controller (LB) or keyboard (the key VODKA binds to LB, Tab by default)

The mod checks the game's code before changing anything. On any other game build it stays idle.

## Install

1. Install VISE 0.8.0 into your VODKA folder (the folder with `vodka.exe`) as described in the
   VISE getting-started guide.
2. Close the game. Copy `SprintJumpMantle.asi` and `SprintJumpMantle.ini` from the zip's `plugins`
   folder into VISE's `plugins` folder (next to `vodka.exe`: `...\vodka\plugins\`).
3. Upgrading from the ViceHook versions (1.0–1.2): remove the old `SprintJumpMantle.asi`,
   `GearLight.asi` or `freemove.asi` from VODKA's `mods` folder so only one copy runs. Your old
   settings can be kept: copy your old `SprintJumpMantle.ini` into `plugins` instead of the new one
   (add `WheelKey = auto` and set `ToggleKey = 0x78` if you like the new defaults).
4. Start the game normally.

To uninstall, delete `SprintJumpMantle.asi`, `SprintJumpMantle.ini` and `SprintJumpMantle.log`
from `plugins`.

## Controls

| Input | Action |
| --- | --- |
| Hold **LB** (or **Tab**) → Gear | The game's own gear actions, lit in the home tower |
| **Ctrl+F9** | Turn the whole mod on/off (off puts the game's limits back) |
| **Ctrl+Shift+F9** | Write your position to `SprintJumpMantle.log` (for adding zones) |

F9 on its own does nothing, so the shortcut doesn't clash with VODKA's F5/F6/F8 hotkeys.

## Settings (`SprintJumpMantle.ini`)

| Setting | Default | Meaning |
| --- | --- | --- |
| `Enabled` | 1 | Mod on at start |
| `ToggleKey` | 0x78 (F9) | Key used with Ctrl (on/off) and Ctrl+Shift (log position) |
| `Settings` | mask | `mask` lifts only the movement limits; `street` copies the street's whole movement settings (1.0 behaviour) |
| `Weapons` | 1 | Allow weapons in the zones |
| `Gear` | 1 | Light up the Gear page in the home tower |
| `WheelKey` | auto | Keyboard key that opens the wheel: `auto` = the LB key from VODKA's `bindings.ini` (Tab by default), a key name (`Tab`, `Q`, `Mouse4`), a hex key code, or `off` |
| `Notifications` | 1 | On-screen messages (needs VISE's overlay) |

## Adding another building

Custom zones apply to movement and weapons. Edit the zone boxes in `SprintJumpMantle.ini`:

```ini
[Zones]
Zone1 = -55 -1015 -5 60 -880 300 ; Pegassi Towers (home)
Zone2 = 20 -1100 -5 100 -1025 300 ; Pegassi Towers (south)
```

Each line is `minX minY minZ maxX maxY maxZ ; name`. Stand in a building, press Ctrl+Shift+F9,
read the positions in `SprintJumpMantle.log`, and add a box around them as `Zone3`, `Zone4`, and so on.

## How it works

- **Gear** ([src/Gear.h](src/Gear.h)): the home tower's property script registers two restriction
  entries on its source `0x4017164C`: gear (`0xDE5B19A5`, mask `0x2000`) and some wearables
  (`0xFF04A867`). While you are in your home lobby or penthouse the plugin removes them with the
  game's own native (`0x98681D8AAD9781C2`), again every half second and whenever the wheel opens,
  so the wheel is always built lit. Ctrl+F9 off puts them back (`0xB08642659114809D`); leaving the
  tower leaves cleanup to the game.
- **Movement** ([src/SprintJumpMantle.cpp](src/SprintJumpMantle.cpp)), for your character inside a zone:
  - clears the movement-limit bits of the movement-settings record (rebuilt every frame from placed
    map volumes) and the motion flags mirrored from it
  - with `Weapons = 1`, hides the home tower's movement-rule volumes (component type 0x8C) from the
    game's volume lookup, which also lifts its no-weapons rule
  - keeps the street movement profile and locomotion tuning (the tower's tuning caps speed below sprint)
  - opens the game's "inside an interior" checks for sprint, jump and mantle
  - hides the penthouse map zones (component type 0xA3) that cap sprint
  - clears a scripted walk-speed cap if one is set

Every patch checks the game's bytes first, leaves a site alone if another mod already hooked it,
and is undone when the plugin unloads. Nothing on disk is changed.

## Build

- **MinGW-w64** (Linux, WSL or MSYS2): `./build.sh`
- **Visual Studio**: run `build.cmd` from an x64 Developer Command Prompt (C++17). It runs the
  offline gear, VISE-bridge and movement-restore tests first, then builds `build\SprintJumpMantle.asi`.

`sdk/vise.h` is the VISE C ABI header from letilav0/VISE v0.8.0 (MIT, see `sdk/LICENSE`).

## Credits

- [VISE](https://github.com/letilav0/VISE) for the plugin framework and SDK.
- [SixCore](https://gta6-mods.io/mods/sixcore) for the native traces used to identify the gear restriction.
- The movement-bit masks, the motion-flag mask and the scripted walk-cap fields follow what the
  VIper Safehouses mod (GPL-3.0, github.com/viper-mods/mod-safehouses) documents for its Sprint
  Indoors feature. This mod's code is its own.

## Changelog

- **1.3.0**: Native VISE plugin (no ViceHook). Gear: the home tower's gear restriction is kept
  off for as long as you are in the home lobby or penthouse, so Show/Hide is always lit (it was
  intermittent when it was only lifted while LB was held); the penthouse area now covers every
  balcony and the helipad stairs; keyboard support (`WheelKey`, Tab by default). On/off moved to
  **Ctrl+F9** (F6 is VODKA's cursor-lock hotkey), position log to **Ctrl+Shift+F9**.
- **1.2.0**: Gear, weapons and movement combined in one ViceHook ASI. F6 restores penthouse movement limits when toggled off.
- **1.1.3**: Renamed to `SprintJumpMantle` (asi, ini, log). An existing `freemove.ini` is copied on first start.
- **1.1.2**: Weapons allowed in the home tower (`Weapons`); only movement bits cleared (`Settings = mask`);
  walk-speed cap cleared; home zone wider at the doors; coexistence with other hooks; patches undone on unload.
- **1.0.0**: First release. Sprint, jump and mantle in the Pegassi Towers lobby and penthouse and in the south tower.

# SprintJumpMantle 2.0.0 â€” Sprint, Jump, Mantle, Weapons, Gear Everywhere

Sprint, jump and mantle beyond Pegassi Towers. Unlock the weapon and gear wheels in restricted areas, including the safehouse lobby and penthouse. Use the original Gear page to show or hide your parachute and body armor, or put on and take off your bandana. You still need to own the items.

Version 2.0.0 includes FreeAlways in one VISE plugin. The mod pauses during story missions by default. Larger, bold notifications stay on screen for 3.5 seconds. Press Ctrl+F9 to toggle the mod or Ctrl+Shift+F9 to log your position.

Requires VISE 0.8.0 for Windows x64 and single-player GTA VI Xbox Series build 1.0.2.1 under VODKA. No ViceHook dependency.

Close the game and back up your INI. Remove standalone FreeAlways.asi and any older SprintJumpMantle or GearLight ASIs. Install SprintJumpMantle.asi in the runner's plugins folder. Keep your existing 1.3.0 INI for automatic migration or use the included defaults for a fresh install. Restart normally.

## Download and source

[Download the tested 2.0.0 release](https://github.com/timmyty/pegassi-towers-free-movement/releases/tag/v2.0.0). The ASI in the installation ZIP is the original marketplace build. Its original C++ changes were unavailable. This repository contains an independent reconstruction based on v1.3.0. The reconstruction passed offline tests and produces a different ASI. In-game equivalence is unverified. See [reconstruction notes](RECONSTRUCTION.md).

## Installation details

For a new installation, copy the contents of the ZIP's `plugins` folder into the `plugins` folder beside `vodka.exe`. The ASI can also create its own default INI. Keep only one copy active across all loaders. For an upgrade, replace just the ASI. Save your old INI outside the plugins folder first. The first launch upgrades the 1.3.0 settings, enables Everywhere and pauses the mod in story missions. Do not use Insert to reload.

Download the [VISE Windows runner bundle](https://github.com/letilav0/VISE/releases/tag/v0.8.0) separately. The mod uses the game's existing wheel and does not grant items. Some scripted restrictions or unclimbable surfaces may remain.

## Settings

Edit `plugins/SprintJumpMantle.ini` while the game is closed.

| Setting | Default | Effect |
| --- | --- | --- |
| Enabled | 1 | Start with the mod on |
| Everywhere | 1 | Set to 0 to limit the mod to the boxes in [Zones] |
| Missions | 0 | Set to 1 to keep the mod active during story missions |
| Weapons / WeaponSelection | 1 each | Lift weapon restrictions and allow selection |
| Gear | 1 | Lift gear and wearable restrictions |
| Controls | 1 | Restore sprint and jump controls disabled by scripts |
| Notifications | 1 | Show status messages in the VISE HUD |
| NotificationSize | 1.00 | Scale the bold, bottom-centre messages. Try 1.50 for larger text |
| LogRules | 1 | Set to 0 to disable the detailed rules log |

Ctrl+F9 toggles the mod. Ctrl+Shift+F9 records coordinates. Change ToggleKey to use another key with the same modifiers. Logs include SprintJumpMantle.log, SprintJumpMantle-rules.log and SprintJumpMantle-map.log. Save logs before restarting if reporting an issue.

To uninstall, close the game and move SprintJumpMantle.asi outside plugins. Keep your INI for later or restore your previous version and its matching settings.

## Build and test

From an x64 Visual Studio Developer Command Prompt with C++17 and the Windows SDK, run `build.cmd`. It runs the offline gear, VISE bridge and movement restoration tests and builds `build\SprintJumpMantle.asi`. The VISE 0.8.0 C header is included. To test fresh settings, 1.3.0 upgrades and repeat launches, run the following from PowerShell with the VISE developer SDK installed.

```powershell
.\tests\host.ps1 -HostExe 'C:\path\to\vise-sdk-host.exe'
```

The MinGW build script is provided for compatibility and has not been verified for this reconstruction.

## Credits

- [VISE](https://github.com/letilav0/VISE) for the plugin framework and SDK.
- [SixCore](https://gta6-mods.io/mods/sixcore) for the native traces used to identify the gear restriction.
- The movement-bit masks, the motion-flag mask and the scripted walk-cap fields follow what the
  VIper Safehouses mod (GPL-3.0, github.com/viper-mods/mod-safehouses) documents for its Sprint
  Indoors feature. This mod's code is its own.

## Changelog

- **2.0.0** Merged FreeAlways into SprintJumpMantle and expanded gear support beyond Pegassi Towers. Added automatic story mission pauses, weapon selection and movement control settings, larger notifications, and 1.3.0 settings migration. All logs now use the SprintJumpMantle name.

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

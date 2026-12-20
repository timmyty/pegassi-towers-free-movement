# SprintJumpMantle 2.1.0
## Sprint, Jump, Mantle, Weapons, Gear Everywhere

Sprint, jump and climb over obstacles in restricted areas, including the Pegassi Towers lobby and penthouse. Use the original LB wheel to select owned weapons and manage gear such as parachutes, body armor and bandanas.

### Install

For single-player Windows x64, tested with VODKA game build 1.0.2.1 and the VISE 0.8.0 bundle. VISE is required. ViceHook, BBC Mods and DiveLight are optional.

1. Close the game. Back up your current ASI and INI. Disable duplicate copies of SprintJumpMantle and standalone versions of FreeAlways or GearLight.
2. Extract the release ZIP into the game runner directory containing vodka.exe. The plugin belongs in \`plugins/SprintJumpMantle.asi\`.
3. Launch normally. A fresh installation creates \`plugins/SprintJumpMantle.ini\`. Updates preserve existing 2.x settings. Restart the game after changing settings. Avoid hot reload.

### Controls

- **Ctrl+F9** toggles the mod. The Ctrl key can still trigger diving while swimming.
- Use the usual weapon and item wheels. Press **A** on a highlighted wearable. No extra action is required for icon updates.
- The HUD shows enable, disable and mission status. The release has no position shortcut, prop previews or plugin log files. VISE can still record plugin initialization.

### Settings

| INI entry | Default | Purpose |
| --- | --- | --- |
| Enabled | 1 | Start enabled |
| ToggleKey | 0x78 | F9 with Ctrl |
| Everywhere | 1 | Set to 0 to limit overrides to configured Zones |
| Missions | 0 | Pause overrides during story missions |
| Weapons / WeaponSelection | 1 each | Weapon permissions and selection |
| Gear / Controls | 1 each | Gear permissions and control handling |
| Underwater / Vehicles | 1 each | Swimming and vehicle support |
| WheelChecks | 1 | Context checks for the original wheel |
| WaterGrenades | 0 | Experimental submerged grenade timing, opt in only |
| Notifications / NotificationSize | 1 / 1.00 | HUD visibility and scale |

Older configuration files can contain LogRules. The release ignores that setting. A sample configuration is included in the source archive.

### Coverage and limitations

- Swimming tests covered a pistol, two longarms, the underwater weapon, binoculars, a handheld flashlight, body armor and a parachute. The fishing rod can be equipped while swimming. Casting is disabled.
- Hat and sunglasses icons and Put On worked with the tested first-slot items. Other styles may need one put-on and removal on land for that session. Different characters and outfits still need coverage.
- Vehicle and aircraft support varies by seat and item. Underwater cigarettes and cigars are unsupported. The preview and experimental tobacco overrides have been removed.
- DiveLight is a separate plugin. This package does not install or change it.

### Roadmap

Check more accessory variants and characters, longarm reloads, vehicle seats, aircraft and submerged explosives. Revisit wet cigarettes and cigars only after reliable placement and cleanup are available.

### Building from source

Open an x64 Visual Studio developer prompt with MSVC and the Windows SDK. Run \`build.cmd\` from the source directory. It runs offline gameplay tests and produces \`build/SprintJumpMantle.asi\`. Run \`tests/host.ps1 -HostExe <path-to-vise-sdk-host.exe>\` in PowerShell for INI and plugin lifecycle checks. The SDK header and its license are in \`sdk/\`.

Based on timmyty/pegassi-towers-free-movement v1.3.0 and the reconstructed 2.0.0 implementation. Wheel layout and wardrobe integration references include fxceless/bbc-mods. See LICENSE for terms.

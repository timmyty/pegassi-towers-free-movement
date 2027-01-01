# SprintJumpMantle 2.2.2
## Sprint, Jump, Mantle, Weapons, Gear Everywhere

Sprint, jump and climb over obstacles in restricted areas, including the Pegassi Towers lobby and penthouse, clubs and bars. Use the original LB wheel to select owned weapons and manage gear such as parachutes, body armor and bandanas.

### Install

For single-player Windows x64, on VODKA or Tequila with game build 1.0.2.1. Tested on VODKA with VISE 1.2.1 and 1.2.2. VISE is required. An "Outdated VISE" watermark comes from VISE itself: replace the VISE files next to the runner with the current bundle. ViceHook, BBC Mods and DiveLight are optional.

1. Close the game. Back up your current ASI and INI. Disable duplicate copies of SprintJumpMantle and standalone versions of FreeAlways or GearLight.
2. Extract the release ZIP into the game runner directory containing `vodka.exe` or `tequila.exe`. The plugin belongs in `plugins/SprintJumpMantle.asi`.
3. Launch normally. A fresh installation creates `plugins/SprintJumpMantle.ini`. Updates preserve existing 2.x settings. Restart the game after changing settings. Avoid hot reload.

### Controls

- **Ctrl+F9** toggles the mod. The Ctrl key can still trigger diving while swimming.
- Use the usual weapon and item wheels. Press **A** on a highlighted wearable. No extra action is required for icon updates.
- **Parachute:** pick any gun from the wheel. RB fires, L3 looks through a longarm's scope or the binoculars, L3 again ends it. LT and RT keep turning.
- **Helicopter pilot:** taking out a longarm, binoculars or the flashlight makes the helicopter hover. Hold LT to look through the sight. RT fires a longarm while hovering, RB fires any gun while flying. Put it away to fly on.
- **Car, truck or boat:** with a longarm or binoculars out, LT looks through them instead of braking or reversing. RB fires, RT still drives.
- **Motorcycle:** pistols fire with RB while riding. Longarms need a standstill and fire with RT.
- **Zoom:** D-pad up and down or the left stick (not under a parachute or while driving), R3 for scopes with two steps.
- **Binoculars in a seat or in the water:** D-pad right tags the person or vehicle you are looking at.
- **Clubs:** with the mod on, the buttons work as they do outdoors, so you grab people instead of dancing. To dance, turn it off with **Ctrl+F9**. A note says so, with your key, each time you enter a club.
- The HUD shows enable, disable and mission status. The release has no position shortcut or prop previews. VISE can still record plugin initialization.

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
| HoldScopeUp | 0 | Also hold the gun up to the camera in a seat, only if the normal scope view does not work |
| BinocularScan | 1 | Tag people and vehicles through binoculars in seats and in the water |
| SeatLog | 0 | Write plugins/SprintJumpMantle-seat.log for bug reports |
| Notifications / NotificationSize | 1 / 1.00 | HUD visibility and scale |

Older configuration files can contain LogRules. The release ignores that setting. A sample configuration is included in the source archive.

### Changes since 2.1.0

- Any owned weapon or tool can be picked in any seat, on motorcycles and under an open parachute.
- Firing from the pilot's and driver's seat, on motorcycles and under a parachute.
- The game's own scope and binocular views in seats and under a parachute, with zoom.
- Tagging through binoculars in vehicles and in the water.
- Helicopters hover while a longarm, binoculars or the flashlight is out.
- Smoking in planes and helicopters, cigars included.
- Taking out a longarm or the binoculars under a parachute shows which button does what.

- 2.2.1: Tequila support.
- 2.2.2: Jumping and climbing inside clubs, tables, counters and railings included, and a note on how to turn the mod off to dance.

### Coverage and limitations

- Clubs: tested in 919, Delights and The Vault, and in the Rusty Anchor bar. Jumping and climbing use the game's own moves, so he still needs room above him. A lamp or low ceiling can stop a jump.
- Story missions keep their own pace. With `Missions = 1` the mod stays active in them, but it does not make you faster where a mission slows you down.
- Swimming tests covered a pistol, two longarms, the underwater weapon, binoculars, a handheld flashlight, body armor and a parachute. The fishing rod can be equipped while swimming. Casting is disabled.
- Hat and sunglasses icons and Put On worked with the tested first-slot items. Other styles may need one put-on and removal on land for that session. Different characters and outfits still need coverage.
- Seats: pilot, driver, passenger and motorcycle use were tested in a limited number of vehicles. Shots only leave a helicopter where nothing of it is in the way: the mark turns red and the gun does not fire otherwise.
- Under a parachute the weapon is put away about a second before landing, so the game lands with empty hands. If nothing warned in time, it is put away at the touch.
- Under a parachute some scopes need R3 pressed a few times before the scope picture appears.
- The game does not aim in a pilot's seat or under a parachute, so the mod fires the gun toward the middle of the view. Pistols, revolvers, shotguns, snipers and launchers fire once per press. An empty gun reloads after about 2 seconds.
- Tagging: if the game does not take a tag from a seat, the mod puts its own mark on the map for that person. A second press removes it.
- The zoom range of each scoped gun is learned when you aim it on foot once and kept in SprintJumpMantle-scopes.txt.
- The fishing rod can be taken out in a seat but not used. The flashlight in a seat still needs work.
- Vehicle and aircraft support varies by seat and item. Underwater cigarettes and cigars are unsupported. The preview and experimental tobacco overrides have been removed.
- DiveLight is a separate plugin. This package does not install or change it.

### Roadmap

Check more accessory variants and characters, longarm reloads, vehicle seats, aircraft and submerged explosives. Revisit wet cigarettes and cigars only after reliable placement and cleanup are available.

### Building from source

Open an x64 Visual Studio developer prompt with MSVC and the Windows SDK. Run `build.cmd` from the source directory. It runs offline gameplay tests and produces `build/SprintJumpMantle.asi`. Run `tests/host.ps1 -HostExe <path-to-vise-sdk-host.exe>` in PowerShell for INI and plugin lifecycle checks. The SDK header and its license are in `sdk/`.

Based on timmyty/pegassi-towers-free-movement v1.3.0 and the reconstructed 2.0.0 implementation. Wheel layout and wardrobe integration references include fxceless/bbc-mods. See LICENSE for terms.

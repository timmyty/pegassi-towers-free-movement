# SprintJumpMantle 2.0.0 reconstruction

This is an independent reconstruction from timmyty/pegassi-towers-free-movement v1.3.0 (2270eefe96e86581eb72230869845d1a121d9579). The original C++ changes were unavailable. The existing 2.0.0 ASI, configuration, runtime logs, change description and SDK informed the implementation. The original ASI has SHA-256 a85069313f30bba50aca88578f6e8c71a97c76cecf7857c0d2bddba195bf11b5. This build is distinct and writes "2.0.0 reconstruction" to the plugin log.

## Implementation and limits

- Uses VISE 0.8.0 game calls and two signature-checked rule hooks. Scope follows Everywhere and Zones. A source/key pair is restored only if the game has not removed it. The filter tracks up to 512 simultaneous pairs. It lets excess entries through. Rules already active before registration may need an area transition.
- A missing story status pauses overrides by default. Missions = 1 opts out. Weapon selection and sprint/jump controls are enabled on active frames. When the mod pauses, normal game logic takes over those controls.
- Notification size follows window height, capped to fit. The VISE overlay must be available. Appearance and timing still need live verification.
- On a legacy 1.3.0 upgrade, the plugin first backs up the original INI beside vodka.exe as SprintJumpMantle.ini.v130-before-200 in the standard layout. An existing backup is preserved. Migration may leave old comments and the unused WheelKey setting intact. A failed backup leaves the INI unchanged.
- Routine diagnostics use SprintJumpMantle.log, SprintJumpMantle-map.log and SprintJumpMantle-rules.log. The optional bypass file is SprintJumpMantle-bypass.txt. Share log excerpts only after reviewing the position data.

## Live test checklist

1. Exit fully. Save the original ASI, INI and logs outside plugins. Replace only the ASI if you already have a 2.0.0 INI. Do not run FreeAlways or a second SprintJumpMantle copy. Start normally without using Insert.
2. Confirm the reconstruction marker, both restriction hooks and the ready message in SprintJumpMantle.log. Check Ctrl+F9 twice, Ctrl+Shift+F9, and the bold 3.5-second notification.
3. Hold LB across the lobby doorway, then try the penthouse and balcony. Verify sprint, jump, mantle, weapon selection, Parachute and Body Armor Show/Hide, and Bandana Put on/Take off. Try a second unrelated restricted location and the keyboard wheel binding.
4. Toggle off in a restricted area and check that normal limits return. Exit while off, then toggle back on. Switch characters and verify no restrictions carry over.
5. With Missions = 0, start and end a story mission. Confirm the pause and automatic resume. Repeat with the mod off to check it stays off.
6. Optionally test Everywhere = 0 and NotificationSize = 1.50 after restarting. Save logs before the next start. To roll back, close the game and restore the original ASI and INI.

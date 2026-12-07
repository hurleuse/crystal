# Class editor

`games/iw6/src/components/class_editor.cpp` holds the Class Editor submenu of Self, and
`games/iw6/src/game/player_data.hpp` wraps persistent `StructuredDataDef` reads, writes and enum inspection. Each class
exposes its name, primary and secondary weapons (with up to three attachments, camo and reticle), lethal and tactical
equipment, the 7×5 perk grid, strike package and killstreaks (Assault, Support, and Specialist streaks, kills and bonus
perks), plus an Equip action while in a match (`class_change::equip_class`).

- **The active mode picks the squad array and stats group.** `LiveStorage_GetStatsGroupForGameMode` (`0x1404468D0`)
  returns `StatsGroup::ranked` (`squadMembers`) in public matches, `StatsGroup::private_` (`privateMatchSquadMembers`)
  offline or in private matches, and `StatsGroup::coop` in Extinction. `LiveStorage_GetSquadMemberIndex`
  (`0x1404466B0`) returns the active soldier index for that group.
- **Standard loadouts live in `mp/playerdata.def`, extended ones in `mp/playerdata_ex.def`.** Slots 0 to 5 sit in the
  37884-byte (`0x93FC`) buffer (`LiveStorage_GetPersistentDataBuffer` / `SV_GetClientPersistentDataBuffer`); slots 6 to
  9 sit at indices 0 to 3 of the 9236-byte (`0x2414`) buffer (`LiveStorage_GetPersistentLoadoutDataBuffer`,
  `0x140446350`, and `SV_GetClientLoadoutDataBuffer`, `0x1404B5F80`), which `GScr_GetCaCPlayerData` (`0x140405870`)
  switches to for class index 6 and up.
- **The selected class is stored as a script name.** In the stock script dump, `_menus.gsc` adds one to the zero-based
  `class_select` choice and passes it to `getClassChoice`, which maps choices 1 through 10 to `custom1` through
  `custom10` and higher choices to team recipes. `giveLoadout` sets `self.class_num` when the loadout is given, so it
  can still describe the old class while dead or using a remote streak. The class change bind compares the slot names
  to `self.pers["class"]`, the selection also used by the class menu. It wraps to the first available slot when the
  selected class is outside the range or at its end, and uses the editor's `inUse` filter for extended slots.
- **Edits write both sides through the engine's structured-data setter.** `LiveStorage_DataSetInternalStringForDef`
  (`0x140444FC0`) handles strings, enums by name, booleans and integers and brackets every write with the memory-guard
  pair (`0x14017ACE0` / `0x14017AAF0`). Each edit queues a client write on `tasks::main` followed by
  `LiveStorage_StatsWriteNeeded`, and while hosting a match a matching write to the server buffer on `tasks::server`
  so `GScr_GetCaCPlayerData` sees it at once.
- **Loadout fields follow `LiveStorage_ValidateLoadout` (`0x140450480`) and `MatchRules_ValidateCustomClass`
  (`0x14069DE70`).** `name` is 16 bytes (15 characters); `weaponSetups.<0|1>` holds `weapon`, `attachment.<0..2>`,
  `camo` and `reticle`; `perks.0`, `perks.1` and `perks.5` hold lethal, tactical and strike package; `abilitiesPicked`
  and `specialistBonusStreaks` are 7×5 boolean grids matching rows 2 to 8 and columns 4 to 8 of
  `mp/cacAbilityTable.csv`; `assaultStreaks`, `supportStreaks`, `specialistStreaks` (`<perk>_ks`) and
  `specialistStreakKills` have three entries each.
- **Every choice is filtered against its `StructuredDataEnum`.** `StructuredDataDef_GetAsset` (`0x14052F6A0`),
  `LiveStorage_InitializeStructuredDataLookupForStatsGroup` (`0x140447590`) and `StructuredData_NavigateByStrings`
  (`0x1405305D0`) resolve the field's enum directly from the loaded definition, so only values the setter accepts are
  offered. Per-weapon attachments come from scanning the weapon's row in `mp/statstable.csv` against
  `mp/attachmenttable.csv` (column 4 reference, column 3 display name) and the attachment enum, which works in the
  frontend as well as in game.
- **Default loadout names carry non-printable localization markers.** `LiveStorage_SetLoadoutNames` fills `name` from
  `MP_LOADOUT_DEFAULT_NAME` via `UI_ReplaceConversionInt`, and `R_TextWidth` (`0x14062BE00`) skips control characters
  `0x1E` and `0x1F` (`SEH_LocalizeTextMessage` also treats `0x16` specially). ImGui renders bytes below `0x20` as
  replacement glyphs, so `markup::runs` skips non-whitespace ASCII control bytes and the editor strips them from
  `loadout.name`.
- **Unsupported class setups are flagged both before and after equipping.** Camo options are checked against
  `WeaponDef::gunXModel` / `camoMaterialTarget` in game (and weapon class in the frontend) and cleared on weapon change
  when unsupported. Primary weapons in the secondary slot check `specialty_twoprimaries` (Overkill), extra attachment
  slots check `specialty_extra_attachment`, reticles require one of the four optics `LiveStorage_ValidateLoadout`
  accepts (`acog`, `reflex`, `eotech`, `hybrid`), and `class_change::verify_loadout` compares `getWeaponsListAll()`
  after `giveLoadout` against `weaponSetups` to alert when any configured weapon was not given.

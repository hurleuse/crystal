# Weapon editor

`games/iw6/src/components/weapon_editor.cpp` holds the Weapon Editor submenu of Weapons, for weapons
(`WeaponCompleteDef`) and attachments (`WeaponAttachment`). Their fields are found by reflection over
`games/iw6/src/game/structs/assets.hpp`: every `bool`, `std::int32_t`, `float`, 32-bit enum and `XModel*` of the
asset, of the structs it holds inline, and of the structs its pointers lead to when those are not assets themselves
(`XAssetHeader` lists the asset types), arrays split per element. A pointer to an array carries its length as an
`Extent` annotation. Edits are kept in
`Settings::weapon_edits` and `Settings::attachment_edits` by asset name and field path and written into the assets
themselves.

- **`BG_GetWeaponForName` (`0x14027D5A0`: name, register callback) registers weapons.** For a name not in the table it
  finds the weapon asset (type `0x23`), appends it to `bg_weaponCompleteDefs` by incrementing `bg_lastParsedWeaponIndex`
  (an `unsigned int`), runs `BG_SetupWeaponIndex` and `BG_SetupWeaponAlts` and calls the callback. The Xbox
  `BG_SetupWeaponDef` is folded into it. `BG_FillInAllWeaponItems` (`0x14027D130`), which `DB_PostLoadXZone` calls,
  runs both again over every registered weapon. The editor applies edits to a weapon and its attachments after each
  `BG_SetupWeaponIndex` (index, skip ammo indices); the stock values are kept from the first time, so a second pass
  writes the same values.
- **`bg_weaponDefs[i]` is the asset's own `weapDef`.** `BG_SetupWeaponIndex` (`0x14027E120`) copies the pointer and
  fills `iAmmoIndex`, `iClipIndex` and `iSharedAmmoCapIndex`; `BG_SetupWeaponAlts` fills `altWeapon`. Writing to the
  asset is what the game reads, and the editor leaves those indices alone. No two registered weapons shared a
  `WeaponDef` on Prison Break (140 weapons) or Strike Zone (141).
- **Attachments are shared assets with optional override blocks.** Prison Break has 70 attachment assets behind the
  weapons' `scopes`, `underBarrels` and `others` lists, 53 of them used by more than one weapon (`xmags` by 45), so an
  edit applies to every weapon carrying it. Each `Att*` pointer is null unless the attachment overrides that group;
  none of the 137 non-null blocks is shared between attachments. The scales are live: `xmags` has `ammunitionScale` 1.5,
  which makes `weaponclipsize("iw6_ak12_mp_xmags")` 45 against 30, and 3 makes it 90.
- **Weapons carry per-attachment timing tables.** `GetStateTimerOverride` (`0x14028D040`: weapon, alternate, anim, found
  flag) serves nearly every `BG_*Time` getter: among the `animOverrides` entries (40 bytes) whose `animTreeType` is the
  anim, it takes the one matching the most of the weapon's attachments and returns `altTime` in alt mode, `animTime`
  otherwise. `BG_ReloadTime` falls back to the state timer when that is 0; `BG_ReloadEmptyTime` uses the found flag
  instead, so a matching entry's 0 counts. `attachment1` and `attachment2` are codes in the `Weapon` layout shifted down
  by 14: the sight number, the under barrel number `<< 3`, or one `others` bit as `32 << k`.
  `GetReloadStateTimerOverride` (`0x14028CF10`) reads `reloadOverrides` by the same codes, in alt mode only. The editor
  shows these tables per attachment combination under each weapon and keys edits by row (`anim_overrides.28.anim_time`).
  With the AK-12's grip Reload Empty time cut from 3567 to 300 ms, an emptied AK-12 with a grip refilled its clip after
  200 ms instead of 1050.
- **A level leaves its writes in the assets.** `BG_ShutdownWeaponDefFiles` (`0x14027E410`, called by
  `Com_FreeWeaponInfoMemory`) only resets the count and `bg_defaultWeaponIndex`, so an asset that stays loaded keeps the
  values written into it. The editor captures each asset's stock values before its first write, keyed by address and
  checked against the name, and always writes the stock value of a field that has no edit.
- **Models are edited by name, among the loaded `XModel` assets.** `Load_WeaponDef` reads 64 entries for `gunXModel`
  and `worldModel`, and `Load_WeaponAttachment` 64 for `worldModels` and `viewModels` but 16 for `reticleViewModels`,
  although a PC `Weapon` has six reticle bits. The index is the camo number, and most entries are null: the menu lists
  the ones the asset fills. A weapon with a camo that has no `gunXModel` entry of its own draws `camoViewModel` with
  the camo's material instead of `gunXModel[0]`. An edit naming a model the level has not loaded (`DB_XAssetExists`,
  `0x140369960`) is skipped.
- **The view model is only built when the weapon changes.** `CG_UpdateWeaponViewmodels` (Xbox name; inlined on PC)
  calls `CG_Weapon_ChangeViewmodelDobj` when `cg.playerWeaponInfo.weapon` differs from the view model weapon, and that
  keeps the anim tree when `cg.prevViewmodelWeapon` still matches. It reads the gun model, the camo model and the
  attachments' `viewModels` and `reticleViewModels` from the assets, so `weapon::rebuild_view_model` zeroes both
  weapons after a model edit. `UpdateViewmodelAttachments` compares `knifeModel` and `rocketModel` with the asset
  every frame, so those need nothing: with `knifeModel` set to `viewmodel_l115a3_gold` a melee added that model to
  the view model `DObj`.
- **`G_RunFrame` is called from `SV_ServerThread`.** Menu edits reach the assets through `gsc::post`, inside a server
  frame, never from the render thread and never while a level loads.
- **The weapon enums list only valid values.** Their `count` sentinels and `WeapFireType`'s burst aliases are gone, so
  reflection gives the menu's choices directly; every registered weapon and attachment on both maps held values from
  those lists. `player_anim_type` is a `PlayerAnimType`, x64-zt's `playerAnimType_t`.

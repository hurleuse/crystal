# Weapons

`games/iw6/src/components/weapons.cpp` adds the Weapons menu and keeps its settings in `Settings::weapons`: the
`Handling` toggles for every weapon and per variant, and shax (with its optional prior anim) and animation mirroring
per variant, keyed by the complete weapon name with camo and reticle cleared (`iw6_ak12_mp_eotech_gl`);
`games/iw6/src/components/weapon_handling.cpp` acts on them, and `games/iw6/embedded/custom_scripts/weapons.gsc`
takes, drops and gives weapons on the script side. A per-variant toggle applies to the weapon whose anim it changes:
the dropped one for a drop, the raised one for a raise.

- **A `Weapon` is 32 packed bits, with PC widths.** The low byte indexes `bg_weaponCompleteDefs` (`0x141885690`, filled
  up to `bg_lastParsedWeaponIndex` at `0x141885680`; `bg_weaponDefs` follows at `0x141885B90`). Then come six bits of
  camo, three of sight (`scopes[n - 1]`), two of under barrel (`underBarrels[n - 1]`), a seven-bit mask over `others`
  and six bits of reticle. Xbox has eight bits of others and four of reticle; PC `BG_GetWeaponNameComplete`
  (`0x14027D780`) and `PlayerCmd_giveWeapon` (`0x1403CF350`) use the PC widths, so the eighth `others` entry is
  unreachable.
- **`giveWeapon` only dual wields when asked.** `PlayerCmd_giveWeapon` (`0x1403CF350`: name, camo variant, dual
  wield) gives a single gun unless its third parameter is set, whatever the name says, and keeps the camo of the name
  when the variant is negative. The stock `_giveWeapon` in `_utility.gsc` passes -1 and asks for dual wield when the
  name contains `_akimbo`, so the embedded scripts give weapons through it.
- **`BG_GetWeaponNameComplete` writes the name scripts use:** base name, at most four attachments in alphabetical
  order, `_camoNN` and `_scopeN`. `G_GetWeaponForName` (`0x140420170`) parses it back but, once the level has
  started, only finds registered weapons through `BG_FindWeaponForName` (`0x14027D1D0`), which compares base names and
  caches its last hit at `0x141885688`.
- **Every stats table weapon is registered at level start.** `_weapons.gsc` precaches `<reference>_mp` for each row
  of `mp/statstable.csv` whose class (column 2) contains `weapon_`; column 4 is the reference. Attachments and camos
  are combined at run time, so any variant of a registered weapon can be given mid-match. Extinction weapons and
  killstreak markers in the table come back as index 0, and juggernaut and Safeguard rows (`iw6_p226jugg`,
  `iw6_magnumhorde`) repeat the display name of the base weapon.
- **Display names are localization keys.** `WeaponCompleteDef::szDisplayName`, `WeaponAttachment::szDisplayName`,
  stats table column 3 and `mp/camotable.csv` column 2 hold keys such as `WEAPON_AK12`, without the `@` LUI adds.
  `SEH_StringEd_GetString` (`0x1404EA540`) finds them as `LocalizeEntry` assets and returns null for a missing key.
  Some carry colour codes (`^3Gold Knife^7`), and stock sniper scopes such as `vksscope` are named a single space.
  Weapon classes have no table: LUI's `Cac.WeaponTypes` maps them to `LUA_MENU_WEAPTYPE_AR` and so on.
- **The camo number is column 4 of `mp/camotable.csv`**, not the row. `giveWeapon` accepts camo `n` when
  `gunXModel[n]` (64 entries) or `camoMaterialTarget[n - 1]` (63) exists and raises a script error otherwise.
- **`PM_Weapon` (`0x1402744C0`) runs for the server copy of every player and again for client prediction**, with the
  same usercmd. Setting `weapState[hand].weaponState` from `raising` (1) or `raising_altswitch` (2) to `ready`
  before it runs makes that call fire instead of finishing the raise, on both sides. `WeaponState` is the Xbox
  `weaponstate_t`; melee 13 to 15, offhand end 22, detonating 23, stunned 27 to 29 and slide 35 match PC code.
- **Each hand has its own fire button.** `PM_GetWeaponFireButton` (`0x1402736E0`: player state, weapon, hand, PC flag)
  returns the `buttons` bit that fires that hand: `0x80000` for a detonator, otherwise attack (1) for the right hand
  and `0x80000` for the left, swapped for a dual-wielded weapon unless the flag is set. Every engine caller passes
  `cmd.buttons & 0x40000000`, a PC-only bit `CL_FinishMove` (`0x140304040`) sets from a per-controller profile byte;
  the Xbox function has no flag. With it clear, mouse 1 fires the left gun of an akimbo pair.
- **Only a weapon change raises from `raising`.** `PM_Weapon_FinishWeaponChange` (`0x140277E60`) goes through
  `PM_Weapon_BeginWeaponRaise` with anim state `0x12` (raise), `0x13` (first raise), `0x1B` (quick raise, after
  `dropping_quick`), `0x1D` (empty raise) or `0x19` (alt raise, state `raising_altswitch`). `PM_Weapon_OffHandEnd`
  (`0x140279C50`) raises the weapon again after equipment with the quick raise anim state too, but leaves the hand in
  `offhand_end`.
- **The first raise follows `used_before`; the quick raise follows the drop.** `PM_Weapon_FinishWeaponChange` (pmove,
  hand 0 weapon state before the change, holdrand; only `PM_WeaponProcessState` calls it) takes the new weapon from
  `cmd.weapon` and picks the empty raise when the clip is empty, the first raise (`BG_FirstRaiseTime`) when the weapon's
  `PlayerEquippedWeaponState::used_before` is clear, the quick raise after `dropping_quick` and the plain raise
  otherwise, then sets `used_before`. The Xbox build asks `BG_PlayerEverHadWeapon` instead. Always First Raise clears
  `used_before` of `cmd.weapon` before the call. `PM_BeginWeaponChange` drops quickly (`dropping_quick`, the quick drop
  anim and time) when its `quick` argument is set, which `PM_Weapon_CheckForChangeWeapon` passes on a ladder or with
  `mantleState.flags & 0x10` and the function forces for a pistol; Always Quick Swap sets it, so the raise that follows
  is a quick one unless it is a first raise.
- **IW4 resets the weapon on a YY; Ghosts raises it again.** When the usercmd weapon is the current one while hand 0 is
  dropping (states 3 to 5), IW4's `PM_Weapon_CheckForChangeWeapon` runs `PM_Weapon_Idle` on each hand and starts
  `WEAP_FORCE_IDLE` (1). Ghosts (`0x140276510`) rebuilds the anim arrays and calls `PM_Weapon_BeginWeaponRaise`
  (`0x1402761F0`: pmove, anim, time, aim spread scale, alt switch, hand) on each hand with `WEAP_QUICK_RAISE` and the
  quick raise time. Double Taps hooks that call (`0x140276788`) and replaces it with
  `PM_Weapon_Idle` (`0x1402789E0`: pmove, hand) and the force idle anim, which `BG_MapWeaponAnimStateToAnimIndex`
  (`0x140287530`) plays as the idle or empty idle anim.
- **IW4 plays no drop anim while sprinting.** `PM_StartSprint` sets `pm_flags & 0x4000`, and a weapon change leaves it
  set. IW4's `PM_BeginWeaponChange` skips the loop that writes `WEAP_DROP`, `WEAP_QUICK_DROP` or `WEAP_EMPTY_DROP` to
  each hand while the flag is set, so the sprint loop anim plays on through the drop time. Ghosts (`0x140272CD0`:
  pmove, weapon, alternate, quick, holdrand) only uses the flag to rule out an alt switch, which leaves that loop as
  the one place it writes `weapAnim` while sprinting; Sprint Swaps puts both hands' `weapAnim` back after the call.
  `PM_Weapon_CheckForChangeWeapon` is its only caller.
- **A positive `grenadeTimeLeft` makes a weapon change instant.** `PM_BeginWeaponChange` skips the drop when the
  hand holds no weapon, a weapon the player lacks, or while `grenadeTimeLeft > 0` (a cooked grenade): weapon time 0,
  state `dropping` or `dropping_quick`, no drop anim and no events. The three tests meet at `0x140272FF9` with the
  answer in `r14d` (1 for instant), the new weapon in `ebx` and the player state in `rsi`. Both paths clear the
  timer. `PM_Weapon` only counts it down while a grenade is held.
- **`CG_SelectWeapon` (`0x1402EFF60`: local client, weapon, alternate) is the client's weapon choice.** `weapnext`
  and `weapprev` are bindings 86 and 90, which `CL_ExecBinding` sends to `CG_CycleWeapon` (`0x1402ECAA0`: local
  client, next); `0x1402F4810` picks the weapon and calls it. It accepts the none weapon (0), and the usercmds then
  ask for it. On PC the `cg_s` labels around it sit one field early: `voice_time` holds the selected weapon and
  `weapon_select` the alternate flag.
- **Vish Glitch is a change to none that only the client makes.** The bind selects none with `CG_SelectWeapon`, and
  a mid hook where `PM_BeginWeaponChange` decides (`pm_begin_weapon_change_instant`) makes the local player's change
  to none instant when the usercmd asks for none. Client prediction drops the gun at once, while the server keeps the
  old weapon in `ready`: it never receives a usercmd asking for none, and `gclient_s.sess.cmd.weapon` keeps the old
  weapon while `cl.cgameUserCmdWeapon` is 0. The desync lives in the client's selection alone.
- **The engine changes to none by itself too.** `PM_Weapon_CheckForChangeWeapon`, the only caller of
  `PM_BeginWeaponChange`, passes it `cmd.weapon` or none: none on a ladder (`pm_flags & 8`, with `quick` set), with
  `weapFlags & 0x80` or `eFlags & 0x200000` (field names from Xbox; what the two bits mean is not known), and for a
  held weapon the player no longer has, which `PM_BeginWeaponChange` makes instant itself. None of those branches
  reads `cmd.weapon`, so the hook asks whether the usercmd names none, not whether the new weapon is none: that test
  made the local player's ladder drop instant, on the server and in prediction. A vished player's usercmd names none
  on a ladder as well; prediction holds nothing by then, and when it starts again from a snapshot in which the server
  still holds the weapon, the change it makes instant is the vish once more. The function keeps its `pmove_t` in the
  home slot of `rcx`, `rsp + 0xA0` at the hook, and reads it back from there at `0x1402731C1`.
- **The weapon is down when `PM_Weapon_OffHandPrepare` runs.** `PM_Weapon_CheckForOffHand` (`0x140276AD0`) calls
  `PM_Weapon_OffHandInit` (`0x14027A130`), which sets hand 0 to `offhand_init` (16) for the quick drop time and clears
  `using_offhand`; `PM_WeaponProcessState` runs `PM_Weapon_OffHandPrepare` (`0x14027A500`: pmove) when that time is
  up, which sets `offhand_prepare` (17), sets `using_offhand` again and starts the pullback. `CheckForOffHand` calls
  it at once when no weapon is held or hand 0 is in state 22, and `OffHandInit` for a throwing knife. Instaswaps and
  the equipment animations hook `OffHandPrepare`, so both start from the grenade coming up.
- **`PM_StartWeaponAnim` is inlined on PC.** It sets `weapAnim` to `anim | (~weapAnim & 0x800)` while `pm_type` is below
  `PM_DEAD` (7; 8 in IW4). `WeaponAnimNumber` matches Xbox and is not the `weapAnimFiles_t` index `StartWeaponAnim`
  takes; IW4's numbering parts from Ghosts' after `WEAP_ADS_RECHAMBER` (7).
- **`StartWeaponAnim` (`0x1402F7A40`: local client, weapon, hand, anim, previous anim, transition time) starts every
  viewmodel animation.** `WeaponRunXModelAnims` (`0x1402F8A20`) calls it when `weapState[hand].weapAnim`, an anim
  state with `0x800` as its restart toggle, differs from `cg_viewModelHand[hand].iPrevAnim`, after mapping the state
  to a `weapAnimFiles_t`. Viewmodel anims are indices 1 to 89. Another index plays that anim at its own speed
  (`GetWeaponStateModifiedAnimRate`, `0x1402F5770`, scales it to the weapon's time for that anim) until the anim
  state changes.
- **The transition time of `StartWeaponAnim` is a blend.** Its common path gives every viewmodel anim a goal weight
  over that time, 1 and a restart for the new anim and 0 for the rest, so the old anim plays on while it fades.
  Mantle anims (60 to 73) blend over 0.1 and 0.15 s or their notetrack instead, a melee anim following another keeps
  its place, and 20 pairs of previous and new anim at `0x1407DD2A0` carry their own times.
- **Force idle is the idle anim with a 0.5 s blend.** For the idle (0) and force idle (1) anim states
  `WeaponRunXModelAnims` (local client, player state, hand; `CG_UpdateViewWeaponAnim` is its only caller, once a
  frame for each hand) looks for a viewmodel anim that has not finished. Plain idle then sets `iPrevAnim` to -1 and
  returns, so the idle only starts once the anim ends; force idle starts it at once with a transition of 0.5, where
  every other state passes 0.
- **A shax replaces the raise anim, and a prior delays it.** The `StartWeaponAnim` detour swaps a raise anim for the
  shax anim and moves it to the shax frame. With a prior it starts the prior anim instead, and the
  `WeaponRunXModelAnims` detour starts the shax anim with the force idle transition once `XAnimGetTime`
  (`0x140557910`: tree, anim) says the prior reached its frame. That time is a fraction of the anim which stops at 1,
  or wraps for a looped anim (the idle is one frame long), so a wrap counts as reached. Any other
  `StartWeaponAnim` call for the hand drops the pending blend.
- **The anims a variant plays are in `PlayerWeaponAnimArrays`, not the asset.** `BG_BuildWeaponAnimArrays` applies the
  attachment overrides of `WeaponCompleteDef::animOverrides` (an extended magazine reload is its own anim, with its
  own length). The server keeps the arrays in `playerState_s`; client prediction keeps them in `cg.weapAnimArrays`
  (`0x1419C9F60`, `Cg::weap_anim_arrays`), rebuilt for the view model weapon before its anims start.
- **Only some weapons refill the alt mode anim set.** `CG_CreateWeaponViewModelXAnimDefs` (`0x1402EC860`: local
  client, weapon, weapon info) fills `anims_two_handed_alt_mode` from the rebuilt arrays (call at `0x1402ECA72`,
  weapon in `ebx`) when `BG_BuildWeaponAnimArrays` fails or the weapon has underbarrel ammo, so the set keeps the
  anims of the last such weapon, which the stock alt glitch shows. When `weapCommon.lastWeaponHand` is left and the
  weapon has left hand anims (`WeaponDef` +64, as an akimbo weapon does), `BG_BuildWeaponAnimArrays` copies them and
  the lists at +72 into the arrays and fails, so the set gets those. Alt Glitch's dynamic source is the weapon and hand
  a mid hook on that call saw last.
- **`cg_viewModelHand` (`0x141AF5650`) is two 32-byte `WeaponHand` entries:** view model `DObj`, its `XAnimTree`,
  rocket model, `iPrevAnim`, `hasAnimTree`. `XAnimSetTime` (`0x140559610`) takes a fraction of the anim and sets the
  old time with it, so earlier notetracks do not fire. `XAnimParts::numframes` counts intervals (`XAnimGetLength` is
  `numframes / framerate`) and is 0 for single-pose anims such as most idles.
- **Most weapons share the knife, mantle and slide anims** (`viewmodel_knife_melee_*`, `viewmodel_mp_mantle_*`,
  `viewmodel_microtar_slide_*`), so every weapon lists them.
- **The evaluated viewmodel tree identifies the animation on screen.** `CG_UpdateViewWeaponAnim` runs before
  `CG_AddViewWeapon` (`0x1402EA850`). Each hand's `XAnimTree` holds a root info index at +8. The PC `XAnimInfo` pool
  (`0x147A146A0`) uses 64-byte nodes with the next sibling at +12, first child at +14, animation index at +18, and
  current weight at +52. The heaviest root child among slots 1 to 89 supplies the primary animation, including the
  sliding path in `WeaponRunXModelAnims` that sets its goal weight directly and the replacement animations from Shax.
  ADS and procedural layers are combined with that primary animation. In an akimbo pair, a selected primary animation
  on either hand mirrors the full first-person viewmodel.
- **The engine derives a separate projection for depth-hacked surfaces.** `CG_AddViewWeapon` submits the hands and
  weapon surfaces with this flag when `viewModelHacks` is enabled. `R_ChangeDepthHackNearClip` updates the flag at
  `GfxCmdBufSourceState` +0x2C30 and invalidates the projection and its dependent matrices each time it changes.
  `R_DeriveProjectionMatrix` writes the row-vector projection at +0x100. Its depth-hack branch at `0x140663061`
  is a mid hook because `R_DeriveViewProjectionMatrix` keeps `rcx` and `r8` live across the original call. A function
  detour clobbered those registers and made the stock viewmodel invisible even in Off mode. Negating the first column
  reflects those surfaces horizontally while keeping their depth. The derived matrix is used for the corresponding
  view and world-to-clip matrices. At `R_DrawIndexedPrimitive` (`0x1406636C0`), the cull state can be swapped for that
  draw using the engine's rasterizer table (`0x14801E880`). Its low two index bits are the cull mode, with front and
  back at 2 and 3. The draw restores the original rasterizer so the engine's state cache stays valid.
- **Render workers draw from the submitted frame's backend data.** `R_ToggleSmpFrame` (`0x14064F870`, name from Xbox)
  alternates between two backend buffers at `0x14804CE00` and `0x148691E80`. `R_DrawCall` (`0x140663460`) gives its
  callback a command buffer context with the backend data at source +0x2698. Mirroring follows that frame's buffer,
  since the client can already be evaluating a different animation when a worker records the draw call.
- **Mirroring was checked with the M27-IAR with VMR Sight on Prison Break.** All put the gun and hands on the left.
  Selecting Idle put them on the left at rest. With only Reload selected, the gun fired from the right, reloaded on
  the left, and returned to the right. Switching to the Kastet kept its stock viewmodel. The test log recorded the
  reload and weapon switch commands without render errors.
- **`G_FireGrenade` (`0x1403E9BF0`: parent, start, velocity, weapon, rotate, fuse) is the throw.**
  `Weapon_Throw_Grenade` calls it with the weapon's `stateTimers.fuseTime` (offset 1168 of `WeaponDef`), and it
  notifies `grenade_fire` on the parent with the weapon name and the grenade, like a throw. The `fire_grenade` builtin
  of the weapons component does the same; a fuse of 0 makes a timed weapon such as the throwing knife disappear on the
  next frame.
- **The pickup hint is drawn from the item's own entity.** `Player_UpdateCursorHints` (`0x140424780`) walks
  `Player_GetUseList` (`0x140423710`) and, for the first `ET_ITEM` whose exact `Weapon` the player lacks, sets
  `cursorHint` to 5 and `cursorHintEntIndex` to the item (`Player_GetItemCursorHint` is inlined on PC). The client's
  `CG_DrawCursorHint` reads the weapon, its name and its icon from `cg_entities[cursorHintEntIndex].nextState`, and
  `cursorHintDualWield` from `item[0].dualWieldItem`, so an item the client never receives has no hint. Nothing is
  set while sprinting, mantling or holding an offhand weapon.
- **An item is usable within `player_useRadius` of the eye and in plain sight of it.** The distance is measured to
  the middle of the item's bounds, and `G_TraceCapsuleComplete` then has to reach its centre of mass from the eye
  (`Phys_GetCenterOfMassFromDObj`, rotated by the item's angles). An item whose origin lies on the floor plane fails
  that trace: it only got a hint while the player was in the air. Items score by view angle plus distance, a
  `trigger_use` 256 better, so what the player looks at still wins over an item at the eye.
- **`hide` is two things.** `ScrCmd_Hide` (`0x14040CE00`) sets `clientMask` to all clients, which keeps the entity
  out of their snapshots, and `eFlags & 0x20`, which `CG_Item` checks before it draws; `showToPlayer` clears both for
  one client. The `stop_drawing` builtin of the weapons component sets the flag alone: the item reaches the client,
  hint included, and is not drawn.
- **`spawn("weapon_<name>")` gives random ammo and a single gun.** `G_SpawnItem` (`0x1403E1E60`) fills the item
  through `TransferRandomAmmoToWeaponEntityState` (a stock between `ammoDropStockMin` and `ammoDropStockMax`, random
  clips) and makes it dual wield only with spawnflag 4. `ItemWeaponSetAmmo` clamps the clip to the clip size and
  writes the left clip, which defaults to the right one, only for a dual wield item.
- **A swap puts the old weapon where the item was.** `WeaponPickup_AddWeapon` (`0x1403E34F0`) drops the current
  primary when both slots are full, moves it to the item's origin and enables its physics when the item had spawnflag
  1; when the item is linked, the dropped weapon is linked to the same parent instead. It then notifies `trigger` on
  the item with the player and the dropped weapon, which the stock `watchPickup` waits for to name and track it.
  Touching an item (`Touch_Item`, `0x1403E2A40`, through `WeaponPickup_Touch`) only moves ammo: stock for a weapon
  that shares it, everything and the item itself for the exact weapon.
- **The Weapon Pickup bind keeps a hidden item at the player's eye.** The Pickup row of a Weapon List page stores the
  complete name of its draft in `Settings::Weapons::pickup`. The bind spawns that item suspended (spawnflag 1, plus 4
  for an `_akimbo` name), fills it, stops it being drawn, starts `watchPickup` on it and moves it to `getEye()`
  every server frame, so the hint follows the player and the engine does the pickup. It is moved rather than linked
  because of the swap above, other players are kept off it with `disablePlayerUse`, and the game state leaves
  undrawn items out of its pickups.
- **The client refuses action slot presses in some weapon states.** `ActionSlotUsageAllowed` (`0x1402E9B00`, name from
  Xbox), which `CG_ActionSlotDown` (`0x1402E9BF0`) and `CG_ActionSlotUp` (`0x1402E9DF0`) ask first, says no while the
  weapon raises, drops or melees (states 1 to 5 and 13 to 15), while sliding unless `PM_Weapon_IsInInterruptibleState`,
  and for weapon and alt mode slots while an offhand is held (18 and 19). `games/iw6/src/components/weapon_handling.cpp`
  jumps over those three checks and keeps the rest: no snapshot, mantling, a ladder, disabled weapons, a vehicle or
  turret. The server needs no change: `PM_Weapon_CheckForChangeWeapon` holds the requested weapon in the user command
  until `PM_Weapon_InValidChangeWeaponState` lets it through.
- **Rechamber Jitter is a non-akimbo weapon running with `lastWeaponHand == left`.** Non-akimbo weapons leave their
  akimbo timers at the asset defaults (`iFireTimeAkimbo = 100`, `akimboStateTimers.iFireDelay = 100`,
  `akimboStateTimers.rechamberTimeOneHanded = 100`, `akimboStateTimers.iRechamberBoltTime = 0`, measured in the running
  game on Prison Break for every bolt-action weapon: `iw6_fp6_mp`, `iw6_l115a3_mp`, `iw6_usr_mp`, `iw6_uts15_mp`, as
  well as non-bolt-action weapons such as `iw6_ak12_mp` and `iw6_mts255_mp`; real akimbo pistols set `iFireDelay = 0`).
  While `weapEquippedData[slot].dualWielding` stays false, `PM_Weapon` only loops hand 0
  (`BG_PlayerLastWeaponHandForViewWeapon` reads `dualWielding`), whereas `PM_Weapon_FireWeapon`, `PM_Weapon_StartFiring`
  and `PM_Weapon_CheckForRechamber` treat `weapCommon.lastWeaponHand == left` (1) as dual wielding. `BG_GetFireTime`
  (`0x140283110`) then returns `fireTime = 100` and `fireDelay = 100` (`fireTime` scales with attachment and ADS
  fire-rate multipliers while `fireDelay` does not, so the loop requires `fireTime == fireDelay > 0`);
  `PM_Weapon_StartFiring` sets `weaponState = firing` (6), `weaponTime = 100`, `weaponDelay = 100` and
  `needsRechamber[0] = true` when `BG_IsBoltAction` (`0x140286970`) holds, and `PM_Weapon_FireWeapon` skips the shot
  and ammo use because `weaponDelay != 0`. After 100 ms `PM_Weapon_WeaponTimeAdjust` expires both timers on the same
  frame and returns `delayedAction = 1` with `weaponTime = 0`. `PM_WeaponProcessHand` calls
  `PM_Weapon_CheckForRechamber` first, which sees state 6 rather than 7 (so `BG_WeaponDoesNotNeedToBeRechambered` never
  runs), starts a rechamber (`WEAP_RECHAMBER` / `WEAP_ADS_RECHAMBER` with the `0x800` toggle flipped, state 7,
  `weaponTime = 100`, `weaponDelay = 1`, event 34 `EV_RECHAMBER_WEAPON`) and returns false. `PM_WeaponProcessHand` keeps
  going with the same `delayedAction = 1`; `PM_WeaponProcessState` returns 0 for state 7, `PM_Weapon_ShouldBeFiring`
  returns 1 because `delayedAction != 0`, and `PM_Weapon_FireWeapon` runs `PM_Weapon_StartFiring` again, resetting the
  timers to 100 / 100 and state 6 without firing. The cycle repeats every ~100 ms hands-free on both server and client
  prediction until a weapon change (at the 100 ms boundary `weaponTime == 0`, so `PM_Weapon_CheckForChangeWeapon` runs
  before `PM_WeaponProcessHand` and `PM_Weapon_FinishWeaponChange` resets `lastWeaponHand`) or toggling the bind off; a
  reload, offhand, mantle or empty clip interrupts the 100 ms loop but leaves `lastWeaponHand == left` set until a
  weapon change, spawn (`PlayerCmd_setSpawnWeapon`) or toggle off. On a non-bolt-action weapon
  `PM_Weapon_CheckForRechamber` returns at once and the `StartFiring` loop silently locks the gun in `firing`, so the
  `rechamber_jitter` bind in `games/iw6/src/components/weapons.cpp` checks `BG_IsBoltAction`, `BG_GetFireTime`
  (`fireTime == fireDelay > 0`) and clip ammo, and toggles `lastWeaponHand` back to right on a second press.

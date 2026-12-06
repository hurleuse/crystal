# Melee

`games/iw6/src/components/melee.cpp` replaces Ghosts' melee and knife lunge with IW4's (from the Xbox 360 dev build).
Lunge Range in the Dvar List sets the reach, 192 by default: the range IW4's Commando gave (`perk_extendedMeleeRange`;
plain `aim_automelee_range` was 128). Weapons with `meleeOverrideValues` keep Ghosts' melee.

- **The lunge target is picked on the client.** `BG_AimAssist_ApplyAutoMelee` (`0x140178E70`) takes the range from
  `BG_GetMeleeAutoAimRange` (`0x140284400`: 100, 60 crouched or prone, or the weapon's override), swaps it for 176
  (192 on Xbox) under `isExtendedMelee` (`0x140178F21` to `0x140178F2F`), calls `AimAssist_GetBestTarget`
  (`0x1401780A0`) at `0x140178F3F` and writes `cmd.meleeChargeEnt` and `meleeChargeDist` (distance minus 30, at
  most 255). It leaves the distance at 0 when `pm_flags` (in `ecx` at `0x140178F81`) has prone, ducked or
  `0x2000`; IW4 only refused prone. Bots call it from `Bot_UpdateMeleeCharge` and `SV_BotThink` with their own
  aim-assist globals, so only the local client's globals (`aaGlobArray`, `0x140C82410`, shared part at `+0x460`)
  get the lunge list.
- **IW4's lunge.** `AimAssist_ApplyAutoMelee` (`0x820F5C90`) fills the same two `usercmd` fields. `PM_MeleeChargeStart`
  sets `PMF_MELEE_CHARGE` (`0x10000`) whenever `meleeChargeDist` is not 0, and `PM_MeleeChargeCheck` starts the move on
  the first frame: velocity toward the target at `2 * meleeChargeDist / delay`, `meleeChargeTime` = delay
  (`meleeChargeDelay`, or `iMeleeDelay` within `player_meleeRange`). `Pmove` then runs `PM_MeleeChargeMove` instead of
  walking or air moves: it slows the speed linearly to 0 over the remaining time, moves with the mean of the two speeds
  (`PM_ProjectVelocity` on the ground normal, then `PM_StepSlideMove`) and clears the charge when the time runs out. So
  the player covers `meleeChargeDist` in the delay unless a wall stops them. The hit is decided when the delay ends:
  `PM_Weapon_MeleeFire` raises the melee event and the server traces `player_meleeRange` (64) along the view,
  `player_meleeWidth` and `player_meleeHeight` 10. A lunge that falls short misses. `PM_Weapon_MeleeInit` (`0x82110398`)
  puts every melee in state 13 with `weaponTime` and `weaponDelay` from the weapon (`iMeleeTime` and `iMeleeDelay`, or
  the charge ones) and raises only the swing sound (45); `PM_Weapon_MeleeFire` (`0x82110330`) sets state 14 and raises
  the melee event (46) when the delay ends, so a plain swing is traced late too.
- **Ghosts decides the hit when melee is pressed.** `PM_Weapon_CheckForMelee` (`0x1402768E0`) calls
  `PM_MeleeChargeStart` (`0x1402674D0`, `pmove_t*` and `pml_t*`), then `PM_Weapon_MeleeInit` (`0x140279550`). If
  `PM_Weapon_MeleeUseChargeAnim` (`0x1402799C0`) agrees, that sets weapon state 13 with the charge anim (11, or 14 for a
  crouched target) and raises event 48 or 49 at once (`PM_AddEvent` at `0x14027971F`); otherwise it reads
  `BG_GetMeleeTime` (`0x1402848C0`: time and delay, scaled by attachments and the 0x800000 perk), throws the delay away
  and sets state 14 (anim 10) and event 47. `HandleClientEvent` (`0x1403CB940`) sends all three to `FireWeaponMelee`
  (`0x14041F3F0`), which traces `BG_GetMeleeRange` (`0x140284820`: 128 with a charge entity, 54 without; called at
  `0x14041F535`) by `BG_GetMeleeWidth` and `BG_GetMeleeHeight` (calls at `0x14041F547` and `0x14041F558`) and stores
  `meleeServerResult`: 1 miss, 2 hit, 3 fatal. `PM_WeaponProcessState` case 13 (`0x1402758DE`, `rbx` playerState, `ebp`
  hand) waits for that result and runs when `weaponDelay` ends; with no result it moves on to state 14. The component
  puts a plain swing in state 13 too, with the delay `BG_GetMeleeTime` gave (about 80 ms for the knife), holds every
  melee event back until the wait ends, raises it there by anim (11 is 48, 14 is 49, anything else 47) and narrows the
  trace to IW4's 64 by 10 by 10. A standing bot dies at 64 units and lives at 75.
- **The misses Ghosts adds are skipped.** On a miss `FireWeaponMelee` zeroes the velocity and calls
  `PM_MeleeChargeClear` (`0x1402674B0`; span `0x14041F869` to `0x14041F885`), and `PM_WeaponProcessState` swaps
  in the `melee_miss` anim (`PM_Weapon_MeleeUpdateAnimFromResult` at `0x140275968`).
- **`PM_MeleeChargeUpdate` (`0x1402675E0`) is Ghosts' move.** It ends the charge when `pm_type` is not normal,
  `eFlags & 0x3800`, `pm_flags` has mantle, ladder (`0xC`) or sliding (`0x100000`), `weapFlags & 2` (offhand) or
  `otherFlags & 0x800`, and otherwise steers toward 30 units from the target (`PM_MeleeChargeCatchupVelocity`,
  `0x140267240`, at most 600 units/s). There is no separate move: `PM_WalkMove` (`0x140269E90`) and
  `PM_AirMove` (`0x140263210`) skip friction while charging. `PM_StepSlideMove` is `0x14026D2D0`
  (`pm, pml, gravity, ?`; walk passes 0, 1). The component keeps those checks and runs IW4's move in place of
  the walk move. The port requires ground contact (`groundEntityNum != 2047`) both when accepting the charge and
  when updating it. An airborne press still starts a plain swing. IW4's dev-build `PM_MeleeChargeCheck`
  (`0x82108FB8`) has no explicit ground-entity check, so that function alone does not establish IW4's airborne rule.
  `PM_MeleeGetEntityOriginVelocity` (`0x1402678A0`) gives the target's origin.
- **Equipment can interrupt a lunge.** IW4's `PM_Weapon_CheckForOffHand` (`0x82112908`) accepts either offhand
  button's rising edge throughout melee. Its first excluded weapon state is 16. Ghosts calls `BG_MeleeChargeShouldLockView` at
  `0x140276B9B` in states 13 through 15 and drops the press if the animation still locks the view. The port bypasses
  that call for its melee weapons. Without the melee-charge flag the stock call already returns zero.
  The usual offhand inventory checks and equip animation still run.
- **`PM_GetEffectiveStance` (`0x140265E70`)** returns 0 standing, 1 prone, 2 crouched and 3 for the last stand
  crawl.
- **The class menu after spawning takes `+melee`.** A probe that presses melee from Lua right after the map loads
  hits CHANGE LOADOUT instead; send `+enter` twice, some 600 frames apart, before the first press.

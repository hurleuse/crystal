# Weapon sway

`games/iw6/src/components/weapon_sway.cpp` makes the sway of a weapon with a scope overlay fade out while the scope
comes up, instead of vanishing on the first frame of ADS.

- **`BG_CalculateWeaponMovement` (`0x14028D960`: state, origin, angles, bob) computes and applies the sway in one
  call.** It runs the base, sway, recoil and bob steps, then `BG_SetWeaponMovementAngles` (`0x14028F330`) subtracts
  `swayAngles[0]` and `[1]` from the angles and the function itself adds `swayOrigin[1]` and `[2]` to the origin. The
  state is `weaponState_t`, `WeaponMovementState` here because `WeaponState` is `weaponstate_t`: 144 bytes on PC, a copy
  each caller fills from its own storage and writes back. `CG_AddViewWeapon` (`0x1402EA850`) keeps it in `cg.swayAngles`
  and its neighbours, `ClientThink_real` in `gclient_s`, `Agent_View` in the agent.
- **`BG_CalculateWeaponMovement_Sway` (`0x14028EB50`) follows the turn rate.** The target is the view angle change since
  `swayViewAngles`, scaled to 60 fps, clamped to `swayMaxAngle` and multiplied by the pitch, yaw, horizontal and
  vertical scales; `DiffTrack` moves the state toward it at `swayLerpSpeed`. An ADS weapon lerps each parameter to its
  `ads` counterpart by `fWeaponPosFrac`.
- **An overlay scope skips all of that.** With `fWeaponPosFrac` above 0 and `BG_GetOverlay(weapon, alternate)->reticle`
  set, the function returns at once, leaving the sway and `swayViewAngles` frozen, or with a dual-FOV sight
  (`BG_HasDualFOVEquipped`, `0x140285AA0`: the first attachment with a sight decides) zeroes the sway angles and origin
  first. The VKS's default scope is dual-FOV, so its sway vanished on the first ADS frame. IW4 only has the return.
- **The component tracks the hip sway and applies it scaled by `1 - fWeaponPosFrac`.** For an overlay scope it runs the
  stock function on a copy of the player state with `fWeaponPosFrac` 0, scales the result for the application that
  follows inside `BG_CalculateWeaponMovement` and restores the unscaled sway once that returns, so tracking carries on
  across frames. The sway reaches zero exactly at full ADS and grows back as the scope comes down, for players, bots
  and agents alike.

# Self

`games/iw6/src/components/self.cpp` adds the Self menu: god mode, ufo and infinite ammo for the local player in
`Settings::self`, a saved location per map in `Settings::Map::location` that the menu loads with `TeleportPlayer` and
tunes axis by axis, and a saved game state per map in `Settings::Map::state`. `Settings::Self::game_state` has an option
for each direction: with `save_with_location` the location's Save also saves the game state, and with
`load_with_location` its Load also loads it. Save and Load are also the `save_location` and `load_location` binds, which
a button fires only while the player crouches.

Location's Save posts a player order to the game thread. On the first save the open page can still have only
the Save row when the action returns. The menu rebuilds it when the game thread publishes the updated settings.

- **Every spawn clears both cheat flags.** `ClientSpawn` zeroes the whole `gclient_s`, ufo included, and sets
  `gentity_s.flags` to `0x20`, which drops god mode. The component writes both bits from the settings before every
  `ClientEndFrame` (`0x1403C8BC0`) of the local player instead of once. No stock MP script touches either bit.
- **`ClientEndFrame` turns the client flags into the move type**, and only for a playing client that is not following
  anyone: noclip (`gclient_s.flags & 1`) is `pm_type` 2 and wins over ufo (`& 2`), which is 3. The next `Pmove`
  uses it.
- **`PM_WeaponUseAmmo` (`0x14027CE30`) is the one place a shot leaves the clip**, called by `PM_Weapon`,
  `PM_WeaponProcessState` and `PM_Weapon_FireWeapon`. Infinite Ammo skips it for the local player, on the server and
  in prediction; IW4's `player_sustainAmmo` is not in the build.
- **`cg_fov` is an archived float from 65 to 80**, registered at startup (`0x1402B8370`, reached from
  `BG_RegisterNetworkDvars`). The component raises the limit to 160 in its `Dvars` facet, and the FOV row reads
  and sets the dvar itself, so the game's own config keeps the value; only the console branch of `_playerlogic`
  puts it back to 65 on spawn. `cg_fovScale` (0.2 to 2) belongs to the scripts, which set it on every spawn.
- **`cg_drawFPS` is registered and never read** (`0x1418BAEF8`); the counter was compiled out. Draw FPS
  (`games/iw6/src/components/frame_rate.cpp`) prints ImGui's frame rate, one frame per `RB_SwapBuffers`.
- **`PM_UpdateViewAngles` (`0x140268A60`) keeps `viewangles` in [-180, 180)** with an inlined `AngleNormalize180`,
  but another branch stores yaw through `AngleNormalize360`.

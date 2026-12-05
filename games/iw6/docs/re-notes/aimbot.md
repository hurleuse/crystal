# Aimbot

`games/iw6/src/components/aimbot.cpp` adds the Aimbot menu. It never moves the view: a shot of the local player that
qualifies becomes a hit on the chosen player's bone, both on the server, where the kill happens, and in the client's own
simulation of the shot, which draws the tracer and the impact.

- **Every bullet goes through one trace function per side.** The server fires with `Bullet_Fire_Internal`
  (`0x1403BC9E0`), which inlines `Bullet_Endpos` and hands each pellet's `BulletFireParams` to `Bullet_FireExtended`
  or `Bullet_FirePenetrate`; both trace with `Bullet_Trace` (`0x1403BE260`). The client simulates its own shots in
  `CG_SimulateBulletFire` (`0x1402F07C0`, called by `CG_FireWeapon` at `0x1402ED7D0`), with
  `CG_SimulateBulletFire_EndPos` inlined, and `CG_SimulateBulletFire_Internal` (`0x1402F17A0`) traces with
  `CG_BulletTrace` (`0x1402EBAA0`). Both traces run from `start` to `end` of the params and fill the same 80-byte
  `BulletTraceResults`; a pellet's first trace starts at `origStart`, later ones after `BG_AdvanceTrace`.
- **Both sides seed the spread with the same time.** The server uses the `gameTime` that `ClientThink_real` passes to
  `HandleClientEvent`, which is `gclient_s.lastServerTime`; the client uses `cg.predictedPlayerState.commandTime`;
  the left hand adds 10 on both. The values match for a shot, so the component keys one decision per shot on it:
  whichever side traces the shot first picks the target and the other follows. The server thread and the client's
  prediction trace a shot in either order.
- **A hit is the trace result the engine would have written.** A genuine headshot on a player reports contents
  `0x2000000`, surface flags `surfType << 20` (7, flesh), hit type entity, the entity number as hit id, the bone as
  part name, the hit location as part group, model 0, every flag clear and `hitClientNum` -1. `Bullet_Process` passes
  the part group to `G_Damage` as the hit location, and `_damage.gsc` turns a head hit into `MOD_HEAD_SHOT`. The
  client spawns the tracer from the muzzle tag to `hitPos`.
- **`Bullet_GetDamage` (`0x1403BD160`) scales by `damageMultiplier`.** It returns the range falloff damage times
  `BulletFireParams.damageMultiplier`, which `Bullet_FireExtended` halves for every enemy a rifle bullet passes
  through. Juggernaut and armor scaling in `cac_modified_damage` multiply it, so a large multiplier kills; the one
  cap is hardcore, where a shotgun pellet on a juggernaut counts for at most 25 before the scale.
- **Hit locations come from the models.** `XModel.partClassification` holds a `hitLocation_t` for every bone, and
  `DObjGetNumModels` (`0x140553640`) and `DObjGetModel` (`0x1405534F0`) reach the models of an entity's `DObj`.
  `G_GetEntityWorldTagPosition` (`0x14041E240`) and `CG_GetEntityWorldTagPosition` (`0x1402A9A60`) share a signature.
- **The engine's own known-hit path does not place a hit on a bone.** `FireWeapon_SendClientEvent` sends other clients
  the client a shot hit, and `CG_SimulateBulletFire_Internal` then skips the trace, inlining
  `CG_SimulateBulletFire_FakeTrace`, which only projects the target's origin onto the shot.
- **`EF_DEAD` is `0x40000` in `entityState_s.lerp.eFlags`.** `BG_PlayerStateToEntityState` sets it while
  `pm_type` is `PM_DEAD` (7) or later. A client entity in the current snapshot has `centity_s.flags & 1`.

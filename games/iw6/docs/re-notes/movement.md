# Movement

`games/iw6/src/components/movement.cpp` implements the movement half of the Game Settings menu: gravity, speed, jump
height, ladder push and back speed from the Dvar List, and the Patches but Wallbang Everything. Each hook reads
`Settings::game` on every call. All but speed apply to every Pmove, server and client prediction alike, players, bots
and agents. It also has the `walk <yaw>` and `walk_jump <yaw>` commands, which walk the local player toward a world yaw
whatever the view does; either one without an argument stops the walk.

- **Ghosts compiled most of IW4's movement dvars away.** `g_gravity`, `g_speed`, `jump_height`,
  `jump_ladderPushVel`, `timescale` and `sv_padPackets` are not in either build. `player_backSpeedScale`,
  `player_strafeSpeedScale`, `player_sprintSpeedScale` and `bg_lowGravity` survive on Xbox only as unreferenced
  `dev_dvar_t` labels; their values were folded into the code. `g_knockback` is still a real float dvar
  (`G_RegisterDvars`, `0x1403E5FA0`, read by `G_DamageKnockback`). Use the `iw4_xbox` dump to see what the dvar
  did and the Ghosts dumps to find the constant that replaced it.
- **`ClientEndFrame` writes `ps.gravity = 800` every frame**; IW4 copied `bg_gravity` there. `Pmove`
  (`0x14026A4E0`) is called by `ClientThink_real`, `SpectatorThink`, `Agent_Think` and client prediction
  (`0x1402C92E0`), so writing the setting into `ps.gravity` before `Pmove` reaches both sides.
- **`ClientThink_real` writes `ps.speed = 190` right before its `Pmove` (`0x1403C9A5F`)**; IW4 copied `g_speed` there.
  `SpectatorThink` writes 400 or 0 and client prediction keeps the speed from the snapshot, so the speed is set by a
  hook on that call (`0x1403C9A7E`) alone.
- **`Jump_GetJumpHeight` (`0x1402578B0`) returns 39 (`0x1407CD2F8`) unless the `alt_jump_height` omnvar is set.**
  `Jump_Check` and the bot path planners call it; the hook replaces only the default, so the omnvar still wins and
  bots plan with the same height players jump.
- **The PC build has back and strafe scales the Xbox build lacks.** `PM_CmdScale_Walk` (`0x1402648C0`) multiplies a
  negative `forwardmove` by 0.7 (`0x1407B4490`) and `rightmove` by 0.8 (`0x1407B7750`) before taking the larger;
  the Xbox dev build uses neither. The hook replaces the back factor in that maximum and rescales the result.
- **`Jump_PushOffLadder` is inlined into `Jump_Check` (`0x140257400`) on PC.** A jump with `pm_flags & 8` (ladder)
  sets the horizontal velocity to 128 (`0x1407B3974`) along the push direction and clears the flag; the hook scales
  it after a successful jump. `Jump_Check` refuses while mantling (`pm_flags & 4`).
- **`PM_StepSlideMove` (`0x14026D2D0`) still has the IW4 bounce patch.** The step-down trace (call at
  `0x14026D8BA`) restores the old position unless the hit is `walkable` or a plain step with `normal[2] >= 0.3`;
  Ghosts adds a check that a step up never rises more than `2 * normal[2] * stepSize`. Depatch Bounces marks that
  trace walkable, as iw4x's `bg_bounces` does. Double Bounces skips the two `Jump_ClearState` calls in the same
  function (`0x14026D356`, `0x14026D3EC`) while airborne and off a ladder.
- **`PM_ProjectVelocity` (`0x140267CC0`) skips the projection that would speed a player up going down a slope.**
  All Angle Bounces always projects, like codxe's replacement.
- **PC ladder movement differs from console; the component restores the console version.** Xbox Ghosts and IW4
  share one `PM_LadderMove`: the climb input is `forwardmove * scale * 0.5` straight up, and strafing goes along
  `(-n.y, n.x, 0)` normalised, where `n` is `vLadderVec`. PC (`0x140266910`) multiplies the climb input by
  `clamp((forward.z + 0.25) * 2.5, -1, 1)`, so the view pitch sets the climb speed and looking down climbs down,
  and builds the strafe vector by projecting the flattened view right onto the ladder plane with
  `ProjectPointOnPlane` (`0x14052ABA0`), so strafing slows as the view turns away from the ladder. The pitch factor
  is `min(1, max(-1, …))` with the 1.0 already in `xmm10`, so skipping the `minss` at `0x1402669D7` leaves it at 1;
  `PM_LadderMove` is the only caller of `ProjectPointOnPlane`, which the component replaces with the console
  vector. `PM_CheckLadderMove`, the ladder bounds, the ±100° yaw clamp, `PM_CmdScale`, the push-off and the
  dispatch in `PmoveSingle` match the console code; the moving platform checks start at entity 58 on PC and 52 on
  Xbox because of the client count.
- **Ladders are a surface flag.** `PM_CheckLadderMove` (`0x140264160`) tests `SURF_LADDER` (8) on the results of its
  two `PM_playerTrace` calls (`0x140264449`, `0x140264528`); Climb Anything sets it there.
- **Barrier clips are `CONTENTS_PLAYERCLIP` (`0x10000`) in the move's trace mask.** Server (`0x2814011` or
  `0x810011`) and prediction masks both carry it, so clearing it in `pmove_t.tracemask` before `Pmove` lets players
  through playerclip-only brushes without editing the clip map, which codxe does instead.
- **The prone check has a trace mask of its own.** `BG_CheckProneValid` (`0x14025BB20`) traces with `0x10011`
  (`0x820015` when the stack argument at `rsp + 0x60` on entry is set) held in `r14d`, not `pmove_t.tracemask`, so a
  player standing inside a playerclip brush could not go prone. A mid hook after the `cmovnz` (`0x14025BBBE`) rewrites
  it like the move's mask.
- **Players are `CONTENTS_BODY` (`0x2000000`) in the same mask.** `PM_playerTrace` clears it for the rest of a move
  that starts inside a player and `PmoveSingle` for the dead, so Disable Player Collision clears it before `Pmove`.
  `StuckInClient` (`0x1403CCE30`), called from `ClientEndFrame`, drives two overlapping players apart and sets their
  `pm_time` to 300; the patch makes it return 0, or players standing in each other would be thrown out.
- **The landing slowdown hangs on `pm_flags & 0x2000`, which `Jump_Check` sets.** On the ground `PM_WalkMove` calls
  `Jump_ApplySlowdown` (`0x140257370`), which scales the velocity by 0.5 or 0.65 once and starts `pm_time` at 1200 or
  1800; `PM_Friction` raises the friction while the flag is set and `Jump_Check` divides the height of the next jump.
  `jump_slowdownEnable` is gone. Disable Jump Slowdown calls `Jump_ClearState` in place of `Jump_ApplySlowdown`, as
  the engine does once the timer has run out, so none of the three applies.
- **`PM_CrashLand` (`0x140264E30`: player state, `pml_t`) deals no damage on `SURF_NODAMAGE` (1).** It reads the
  flag from `pml->groundTrace`. A damaging landing sets `pm_flags |= 0x80` with a `pm_time` of up to 2000 and sends
  event 159 plus the surface type with the damage. Disable Fall Damage sets the flag before the call, which keeps
  the landing sound and the view dip; iw6-mod skips the whole function instead.
- **Elevators is iw6-mod's `g_enableElevators`: three trace results.** `PM_JitterPoint` (`0x140264AA0`) accepts a
  jittered position when neither trace of its loop (`0x140264CF7`, `0x140264D4C`) starts solid, and `PM_CheckDuck`
  lets a crouched player stand when a trace of the standing bounds is not `allsolid`; the patch clears both
  results, and a player who stands up into a solid rises through it. The `PM_CheckDuck` traces are inlined calls
  through `pmoveHandlers` in the newest build, so that one is a mid hook behind the call (`0x140263C79`) with the
  `trace_t` at `rbp - 0x30`; the old build calls `PM_trace` there (`0x14021F0E3`).
- **A walk is steered in the usercmd, not in Pmove.** `CL_CreateCmd` (`0x140305DB0`: result, local client) builds
  each command for `CL_CreateNewCommands` (`0x140302BC0`), which has already advanced `cl.cmdNumber`. The hook
  rewrites `forwardmove` and `rightmove` afterwards, so prediction and the server run the same command. Pmove takes
  the view yaw as `cmd.angles[1] * 360 / 65536 + ps.delta_angles[1]` and walks along
  `forward * forwardmove + right * rightmove`, so the two moves are the cosine and the negated sine of the turn from
  the view to the wanted yaw, scaled until the larger is 127.
- **`PM_WalkMove` (`0x140269E90`) reads the moves from `pm->cmd` and the speed from `PM_CmdScale_Walk` on a copy.**
  The wish speed comes out as `ps.speed * max(|forward|, 0.8 * |right|) / 127`, with the back factor on a negative
  forward, so a steered command would slow down as the view turns away. For those commands the hook returns the
  scale of a full forward command instead. The server runs a command up to a server frame after the client made
  it and prediction replays the last ones every frame, so a steered command is recognised by its `serverTime`, kept
  for the 128 commands of `cl.cmds`, and not by the walk still being on.
- **`ps.velocity` holds whole numbers after a Pmove.** A sideways rest that friction takes less than half a unit off
  per frame never decays, so a walk, like a held stick, can settle a degree or two off its yaw after a slope or a
  wall pushed it aside.
- **`cg_pmove` (`0x141AFADC0`) is the `pmove_t` client prediction reuses** (`CG_PredictPlayerState_Internal`,
  `0x1402C92E0`); between predictions it keeps the last command, the bounds and the trace mask. The client entry of
  `pmoveHandlers` only reads (trace, entity info, state, origin, velocity, tag position, turret weapon; it has no
  `playerEvent`, checked in the Xbox build) and events go into the player state, so `Pmove` on a copy of it with a
  copy of `cg.predictedPlayerState` changes nothing else.
- **`walk_jump` asks Pmove where the next command leads.** While the player is on the ground it runs the command it
  is about to send on such a copy, and repeats it until the copy is on the ground again or 18 units (the step
  height) below where it stood, for a second at most. Only the fall ends the walk, with the jump button (`0x400`)
  in that command. One command ahead is not enough: a wall or a bump can lift the player off the ground a few
  units before the edge, and it then crosses the edge in the air.
- **`Jump_Check` only jumps a standing player.** It also refuses within 500 ms of the last jump and when the
  previous command already had the button, which it then clears; a `walk_jump` that ends crouched just stops.

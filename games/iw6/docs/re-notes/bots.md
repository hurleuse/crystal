# Bots

`games/iw6/src/components/bots.cpp` keeps bots in the match when the stock scripts would drop them for team balance, and
freezes them when the `bots.frozen` setting is on; `games/iw6/embedded/custom_scripts/bots.gsc` spawns bots for the
menu.

- **Team balance kicks bots through the `kick` builtin.** `bot_connect_monitor` in `maps/mp/bots/_bots.gsc` drops
  bots over a team's limit with `bot_drop`, and `spawn_bot_latent` drops a bot that cannot spawn within 60 seconds;
  both call `kick(entity_number, "EXE_PLAYERKICKED_BOT_BALANCE")`. A bot that is not dropped is asked to leave again on
  every pass of the monitor, and one that cannot spawn stays connected without spawning.
- **`kick` is `GScr_KickPlayer` (`0x14040E330`).** It accepts only a reason whose first 16 characters are
  `EXE_PLAYERKICKED`, in any case, and tail-calls `SV_KickClientNum` (`0x1404B2B10`: client, reason) with the
  script's string, which no other caller passes. The component detours `SV_KickClientNum` and ignores that reason.
- **A bot's input is a `usercmd_s` like a player's.** `SV_BotUpdateBots` (`0x1404A70D0`) runs `SV_BotThink`
  (`0x1404A6170`: client, command) for every playing bot, which starts from a copy of an earlier command, stamps
  `svs.time` and lets the AI fill buttons, movement, view angles and weapon; a second pass hands each command to
  `SV_ClientThink`. Replacing it with the last applied command (`gclient_s.sess.cmd`) under the new time and without
  buttons or movement stops the bot while pmove still runs, so gravity and knockback act on it. The `freezecontrols`
  builtin freezes pmove instead. With the view angles held, `SetClientViewAngle` sticks on a frozen bot.
- **`spawn_bots(count, team, …)` is reachable as `level.bot_funcs["bots_spawn"]`.** It adds the bots, sets their team
  (`allies`, `axis` or `autoassign`) and starts their think thread, like the lobby's bot settings do through
  `bot_connect_monitor`. Calling it through the table keeps an embedded script from linking `maps/mp/bots/_bots`, and
  `level.bot_funcs` is undefined where no bot support was initialised. The menu calls `spawn_bot` on the level, and
  the script picks the host's `sessionteam` or the other one, falling back to `autoassign` when that is `none`
  (free-for-all) or `spectator`.
- **The spawn callback assigns a slot in the requested team's pool.** `spawn_bot_latent` calls it after
  `SpawnTestClient` and setting `bot_team`, before starting `bot_think`. Each menu bot takes the team's lowest
  unoccupied slot and keeps it for respawns and Players > Save. Disconnected bots free their slots, and
  `ClientConnect` (`0x1403CDAC0`) clears the assignment before reusing a client number. A bot assigned to an empty
  slot spawns with its generated profile. Players > Save writes the profile directly into the assigned slot.
- **The Players script handles `connected` after the spawn callback.** `VM_Notify` queues the thread that handles
  `begin` for the script runner, so the spawn callback runs before that thread emits `connected`. The
  [Players connection watcher](players.md) gets no saved team for a bot assigned to a pool. `ClientUserinfoChanged`
  runs earlier, when `SV_AddBot` connects from `NA_BOT` before setting `testClient` to `TC_BOT`. Profile restoration
  for connecting bots waits for the spawn callback or the `connected` watcher.

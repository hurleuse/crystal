# Players

`games/iw6/src/components/players.cpp` adds the Players menu and keeps profiles in `Settings::maps`.
Players and auto-assigned bots use client-number slots. [Bots spawned for a team](bots.md) use that team's slots.
`games/iw6/embedded/custom_scripts/players.gsc` does the team changes on the script side.

- **Name, clan tag, rank and prestige live in `gclient_s.sess.cs`**, the `clientState_s` the snapshots carry to every
  client. `ClientUserinfoChanged` (`0x1403CE530`) copies the cleaned userinfo name there (into `sess.newnetname`
  instead while `level.manualNameChange` holds), copies `ec_usingTag` and `ec_TagText` into `use_elite_clan_tag` and
  `elite_clan_tag_text` (snapshots copy up to four characters into `clientInfo_t.elite_clan_tag_text`), and updates
  `level_bgs.clientinfo`. `setRank` (`PlayerCmd_SetRank`, `0x1403D7250`) writes `rank` and `prestige` and refuses
  values over 255. The rank scripts call it on connect and on every rank up — in non-matchmaking games `_rank.gsc`
  passes `(0, 0)` — and the bot scripts again shortly after a bot's first spawn. The component reapplies a saved slot
  after both functions; without a saved slot, the local human player keeps `Live_GetRankMP` (`0x140453C20`) and
  `Live_GetPrestigeMP` (`0x140453B70`) in MP and their current `GamerProfile` clan tag across `ClientUserinfoChanged`.
- **`NET_IsLocalAddress` returns true for bots (`NA_BOT`, 0) as well as `NA_LOOPBACK` (2)**, so `sess.local_client`
  holds for bots too. Telling the local human player apart on the server checks `svs.clients[i]` for
  `remote_address.type == loopback` and `test_client == none`.
- **Editing the local player's clan tag, rank or prestige syncs back to persistent storage.** Clan tag edits call
  `GamerProfile_SetUsingEliteClanTag` (`0x140318840`), `GamerProfile_SetClanName` (`0x1403185C0`) and
  `GamerProfile_UpdateProfileAndSaveIfNeeded` (`0x1403188D0`, misnamed `Live_GetXuid` in the PC dump) on the main
  thread; rank and prestige edits update `experience`, `squadMemXP`, `prestige` and reserved `prestigeLevel` in
  persistent data so Customize Appearance, the lobby and future matches stay in sync.
- **`G_RunFrame` owns the thread's `bgs_t` pointer.** It stores the server's `bgs_t` at offset 16 of the thread's TLS
  block on entry and clears it on exit; `player_die` dereferences it through `BG_SetConditionValue`, so killing from
  outside that window crashes. `Scr_RunCurrentThreads` (`0x14047D3B0`) is called only inside it, three times per frame,
  and is where script builtins such as `suicide` and `kick` normally run. `gsc::post` queues work for that window from
  other threads: a task on the `tasks::server` queue under the `gsc::scripts` scope, which the gsc component cancels
  when the scripts are freed so nothing reaches the next level.
- **`PlayerCmd_Suicide` (`0x1403D6240`) can be called directly with an entity reference.** It reads no script
  parameters, clears god mode and calls `player_die`, which does nothing unless the player is alive.
- **`TeleportPlayer` (`0x1403E8130`) is the whole teleport.** It sets the origin one unit up, flips the teleport bit,
  calls `SetClientViewAngle` (`0x1403CECC0`) and relinks. It reads its origin and angles before writing anything, so
  the player's own `ps.viewangles` can be passed. An origin on a wall leaves the player stuck in it; move it off the
  surface along the trace normal.
- **`bulletTrace` is `G_LocationalTrace` (`0x1403E5AA0`) with content mask `0x2806831`, or `0x80A831` without
  characters.** The hit is `start + (end - start) * fraction`.
- **`ClientSpawn` (`0x1403CDFB0`) takes the origin and angles the script's `spawn` chose.** The scripts set
  `sessionstate` first, so `playing` tells a real spawn from a spectator or intermission one, and `sess` survives the
  reset of the client.
- **A team change goes through `luinotifyserver`.** The team menu sends the `lui` client command, and
  `Cmd_LuiNotifyServer_f` (`0x1403D85A0`) pushes the value, then the channel, and notifies `luinotifyserver`; a notify's
  parameters are pushed last first. `_menus.gsc` answers `team_select` (0 axis, 1 allies, 2 auto, 3 spectator) with
  `setTeam`, which checks team permissions, updates the team counts, `pers["team"]` and `sessionteam`, suicides a
  living player and waits for `class_select`. Bots never send that, so the stock `move_bots_from_team_to_team` sets
  `bot_team` and sends `class_select` with `bot_class` itself; `custom_scripts/players.gsc` does the same.
  `spawnClient` ignores a second request while one waits (`waitingToSpawn`).
- **`spawnClient` applies `self.addToTeam` before it spawns**, a team switch on death left over from IW5 that no stock
  IW6 script sets. The embedded script takes the saved team from `restore_connected_profile()` on connect in team
  modes. The method returns undefined for a bot that already has a team slot, so its menu choice takes effect on
  the first spawn. Free-for-all modes set `sessionteam` to `none` (`Team::free`).
- **`Scr_Notify` (`0x140419B30`) is `Scr_NotifyNum(entity number, 0, string, parameter count)`.**
- **`SV_KickClient` refuses the host of a private match** and sends `EXE_CANNOTKICKHOSTPLAYER` instead.
- **`mapname`** is registered by `G_InitGame` and names the running map.

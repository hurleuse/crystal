# Game settings

`games/iw6/src/components/game_settings.cpp` adds the Game Settings menu, modelled on codxe's IW4 menu: Dvar List,
Patches, Timer Reset, Grace Period, Match Bonus, Rounds, Change Map and Information. Its settings live in
`Settings::game`; `custom_scripts/game_settings.gsc` does the script side through the `game_settings()` builtin.

- **Ghosts has no `timescale` dvar, only `com_codeTimeScale` (`0x144734D2C`).** `Com_TimeScaleMsec` is inlined into
  the virtualised `Com_Frame` and scales by that value alone, and map restarts reset it to 1. Only slow motion writes
  it: `Com_SetSlowMotion` (`0x14045AED0`) sets it at once when start and end are equal, and otherwise sets
  `g_slowmoCommon.enable` (`0x144734C58`), which the inlined `Com_UpdateSlowMotion` clears once its per-frame steps
  reach the end value, leaving that value in place. The script builtin (`ScrCmd_SetSlowMotion`, `0x140405450`) only
  writes configstring 10; `CG_ParseTimeScale` (`0x1402D02E0`) calls `Com_SetSlowMotion` from it, also at every map
  start (the "0 0 0 1" that `G_InitGame` writes). A dedicated server has no cgame and so never slows down, which is
  why iw6-mod replaces the builtin there; a listen server needs nothing. The killcam slows to 0.25 and back to 1, and a
  skipped killcam sets `(1, 1)`, so the component records the end value of each call and writes the setting from
  `G_RunFrame` only while no ramp runs and that end value is 1. The `timescale` command sets the same setting,
  clamped to the slider's range.
- **Wallbang Everything replaces `BG_GetSurfacePenetrationDepth` (`0x14027D2C0`: weapon, alternate, surface type)**, in
  `games/iw6/src/components/weapons.cpp`. `Bullet_FirePenetrate` and `CG_SimulateBulletFire_Internal` stop at a depth of
  0, which surface type 0 always has, and otherwise take `distance / depth` off the damage multiplier for up to five
  surfaces. The patch returns the largest float, so every surface lets a bullet through undamped.
- **IW4 padded snapshots with `svc_nop`; Ghosts has none.** `CL_ParseMessage` (`0x140310980`) treats byte 0 as a
  gamestate and stops at 7 (`svc_EOF` on PC, 6 on Xbox). `SV_EndClientSnapshot` (`0x1404C8E60`) writes the rank data
  and the end marker through `MSG_WriteByte` (`0x14045DA00`, a thunk into the protected section), so Pad Packets
  appends its zero bytes after it, where the client never reads. The message buffer is `0x20000` bytes and an
  overflow drops the client with `EXE_SERVERMESSAGEOVERFLOW`, so the padding is cut to the space left. A client
  watching a killcam gets none: `SV_HandleKillcam` copies `sess.isInKillcam` into `client->header.isInKillcam`
  before each snapshot is built.
- **The lag of `sv_padPackets` is fragmentation.** IW4's `SV_WriteSnapshotToClient` ends with one `MSG_WriteByte(0)`
  per pad byte. `SV_SendMessageToClient` Huffman codes the message, where a zero is 3 bits in both games
  (`msg_hData` in IW4, `g_huffWriteData` at `0x14092CB00`), so the padding costs 3/8 of its count on the wire.
  `Netchan_Transmit` splits anything from 1250 bytes up (1248 to the host and 1246 to others on PC,
  `NET_GetMaxFragmentLength`) into fragments of that size and sends the first; the server then sends one more per
  frame and builds that client no snapshot until the last has gone. A snapshot in N fragments so arrives N - 1
  frames late and the client gets 20 / N of them a second: 2 fragments from about 3300 pad bytes, 5 at 15000.
- **Ghosts deflates the padding away and delays what is left.** `SV_SendMessageToClient` (`0x1404C98E0`) uses zlib
  instead of Huffman for a message over `sv_zlib_threshold` (1200) and under `0x4000` bytes, or one
  `SV_BeginClientSnapshot` flagged (`msg_t.useZlib`, while a client has not acknowledged its baselines): 15000 zeros
  left as 111 bytes. `SV_Netchan_Transmit` also flags a compressed message over `sv_hugeSnapshotSize` (4000), and
  `SV_SendFragmentForClient` (`0x1404C9800`) then adds `sv_hugeSnapshotDelay` (200 ms) after its last fragment.
  While Pad Packets is on, both sizes are held at their maximum, which leaves IW4's numbers: measured on the host,
  20 snapshots a second up to 2500, 10 at 3500 and 5000, 7 at 7500, 5 at 10000 and 12500, 4 at 15000.
- **Fragments leave from two places.** `SV_SendClientMessages` (`0x1404C9070`) sends one for a client whose
  `nextSnapshotTime` has passed, and the loop at the end of `SV_SendSnapshots` (`0x1404C9B80`, IW6's
  `SV_FlushFragments`) one for every client that has any, whatever the time. Each sets `nextSnapshotTime` to
  `sv_remote_client_snapshot_msec` (100) ahead, so in practice only the second one runs: one fragment a frame, as
  in IW4 at a LAN rate. IW4 waited `SV_RateMsec` between fragments instead: 15 ms for a LAN address (rate 99999),
  62 ms at a rate of 25000, which is every second frame; Ghosts only counts bytes against `band_*players` when
  `onlinegame` is set.
- **The map and game type lists are filled lazily.** `UI_UpdateArenas` (`0x1404FB090`) rebuilds them when its flag
  (`0x1476A6994`) is set, and the frontend only calls it from its map menus, so both are empty at startup. The menu
  queues it with `Cbuf_AddCall` so it runs on the main thread. Game types come from
  `maps/mp/gametypes/_gametypes.txt` (`UI_GetGameTypesList_FastFile`): 108-byte `gameTypeInfo` entries at
  `0x1476A390C`, count at `0x1476A3908`. Maps come from the arena files: 4648-byte `mapInfo` entries at
  `0x1476A699C`, count at `0x1476A6998`, with `isAliensMap` at 2708, `mapPack` at 2712 and a bit per game type
  index at 2720. No map supports `mugger`, and only Extinction maps support `aliens`.
- **The first row of `mp/gameTypesTable.csv` is not a game type**, so the game type list is not taken from it.
- **Rounds follow codxe's script.** `game["roundsWon"]`, `game["teamScores"]` and `game["roundsPlayed"]` behave as
  in IW4. The script starts after `prematch_over`, once `Callback_StartGameType` has set the scores up, and reports
  the score back with `report_rounds` because the menu cannot read script variables.
- **The time limit is a watched dvar that a script can override.** `getTimeLimit` returns
  `getWatchedDvar("timelimit")`, in minutes, and that returns `level.overrideWatchDvars["scr_<gametype>_timelimit"]`
  once `setOverrideWatchDvar("timelimit", minutes)` has set it (in overtime `getTimeLimit` returns the
  `overtimeTimeLimit` dvar instead). `getTimeRemaining` is that limit minus `getTimePassed`, the time since
  `level.startTime` less `level.discardTime`; `gameTimer` sets both on `prematch_over`. `checkTimeLimit` writes the
  game end time from it every second, and leaves it alone while `level.timeLimitOverride` is set (a planted bomb).
  Timer Reset is always on: it keeps the override at Reset To, so the clock starts there, and adds the time passed
  to `level.discardTime` once Reset At seconds are left, which the HUD shows within a second.
- **The match bonus line is `player.matchBonus`, read when the outcome screen is built.** `teamOutcomeNotify` and
  `outcomeNotify` copy it into the `ui_round_end_match_bonus` omnvar and the round end HUD shows it when it is
  above 0. Stock scripts only set it in matchmaking games (`updateMatchBonusScores`), so the script sets it on
  `game_ended`, which `endGame` notifies a frame before either screen.
- **An integer omnvar outside its range is a script error.** `mp/omnvars.csv` gives each one a minimum and a maximum
  (columns 6 and 7) and `PlayerCmd_SetClientOmnvar` (`0x1403D26C0`) raises on anything else. The definitions are 56-byte
  `OmnvarDef` entries at `s_omnvarDefs` (`0x1479A1700`: name, flags at 8, type at 12, initial at 16, offset at 32,
  bits at 36, minimum at 40, maximum at 44); `ui_round_end_match_bonus` is 0 to 9999 in 14 bits, hence the slider's
  range.

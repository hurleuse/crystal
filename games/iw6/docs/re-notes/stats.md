# Stats

`games/iw6/src/components/stats.cpp` adds `unlockstats`, which writes the local player's persistent data the way the
menus do.

- **Persistent data is one `mp/playerdata.def` buffer per controller and stats source.** The buffers start at
  `0x1446FD9F4`, 132200 bytes per controller and 37893 per source, with a valid flag 4 bytes before the next one.
  `LiveStorage_GetActiveStatsSource` (`0x140446170`) picks the source and `LiveStorage_GetPersistentDataBuffer`
  (`0x140446480`) returns the active buffer, or null before the stats have arrived. `0x140446350` looks similar but
  returns a different, 9236-byte buffer.
- **Writes go through a path of script strings.** `LiveStorage_PlayerDataSetIntByNameArray` (`0x14044A840`: controller,
  path, path length, value, stats group) formats the value and hands it to `LiveStorage_DataSetInternalStringForDef`.
  A path the definition does not have, or a write before the stats exist, is a `Com_Error` drop. Array indices are
  decimal strings. `SL_GetString` adds a reference, which `SL_RemoveRefToStringOfSize` with `strlen + 1` releases.
- **Reserved values sit outside the definition's paths.** `LiveStorage_PlayerDataSetReservedInt` takes the buffer and
  a name such as `prestigeLevel` or `extinction_tokens`, and the engine passes null modified flags for the local
  player.
- **`LiveStorage_StatsWriteNeeded` (`0x14044F470`) queues the upload.** Without it the changes last only until the
  stats are read again. `LiveStorage_StatsWriteNotNeeded` (`0x14044F4B0`) clears the same flag.
- **The unlock tables say what to unlock.** Column 3 of `mp/squadunlocktable.csv` names the purchase challenge of
  every weapon, attachment, perk and killstreak, set per squad member under `squadMembers.<n>.challengeState`. Rows
  of `mp/allchallengestable.csv` name a challenge in column 0 and give tier targets in columns 9, 11, … up to 23. The
  only purchase challenges in `mp/unlocktable.csv` are `ch_squad_member1_purchase` to `ch_squad_member10_purchase`.
- **`StringTable_GetColumnValueForRow` returns an empty string out of range**, so reading past the last column is safe.

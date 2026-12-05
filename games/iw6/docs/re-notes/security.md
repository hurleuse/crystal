# Hardening

`games/iw6/src/components/security.cpp` holds the fixes for engine bugs that untrusted input can reach.

- **`HudElem_SetEnumString` is replaced, not patched.** The engine formats the string a script assigned to
  `alignx`, `aligny`, `horzalign`, `vertalign` or `font` into a 2048-byte stack buffer with `sprintf`, and then drops
  the text, because `Scr_ErrorInternal` takes no message. The detour has no buffer and reports through `gsc::error`.
- **A hud element script field is 56 bytes on PC.** `GameHudelemField` is the Xbox `game_hudelem_field_t` with an
  8-byte name pointer and an 8-byte offset; a setter gets the entry and the list of names its value may take.
- **Any client can end the match in the stock scripts.** `_menus::watchForLeaveGame` runs for every player and calls
  `forceEnd` on the `end_game` LUI notify; only the pause menu keeps the button from the others.
  `Cmd_LuiNotifyServer_f` (`0x1403D85A0`) turns the client command `lui <index> <value> <server id>` into that
  notify and finds the channel with `NetConstStringMap_GetStringAtIndex(NETCONSTSTRINGTYPE_LUI, atoi(index))`
  (`0x14024BA10`); `end_game` is index 9. The detour drops `end_game` unless the sender's netchan
  address is loopback, and reads the index with `atoi` as the engine does, so `9abc` does not slip past it.
- **Most fixes other IW6 clients carry are not needed in this build; iw6-mod patches the older one.**
  `SV_PacketEvent` (`0x1404BD600`) already ignores a negative `reliableAcknowledge` and clamps it to
  `reliableSent`. The `sprintf` in `SV_AddBot` and `SV_AddTestClient` only receives a name cut to 31 characters and
  a userinfo string built from numbers, which cannot fill its 1024 bytes. `UI_ReplaceDirective` (`0x140520DB0`)
  stops writing its 256-byte `[{…}]` buffer at 255, `NET_DeferPacketToClient` (`0x1404620A0`) drops a packet over
  1262 bytes, and the player card server command (`0x1405CF710`) checks both of its indices against 41. The out of
  band `print` only copies 256 bytes into `clientConnections.serverMessage`.

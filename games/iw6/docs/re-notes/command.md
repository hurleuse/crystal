# Commands

`games/iw6/src/game/command.hpp` adds commands to the engine. A command is a static function of a component's `Commands`
facet, named after the command, and its parameter type picks the kind: `command::Console` or `command::Server`; see
`games/iw6/src/components/command.cpp`.

- **There are two command lists.** `cmd_functions` (`0x14467E3C8`) with `cmd_args` (`0x14467E270`) and
  `sv_cmd_functions` (`0x1446813F8`) with `sv_cmd_args` (`0x14467E320`). A node is `cmd_function_s` (next, name,
  function) in storage the caller owns, and `Cmd_AddCommandInternal` ignores a name that is already listed.
- **The overlay can borrow names for a dvar lookup.** Completion names and submitted history entries have a
  final NUL when the overlay calls IW6. A console command queued for the main thread needs its own copy.
  In a live check, completion showed the value and limits of `cg_fov`, submitting it logged its value,
  and an `echo` followed by a private `map` command ran in order.
- **A server command is a console command whose function is `Cbuf_AddServerText_f`.** That function (`0x14043C2D0`)
  is empty and only compared by address: `Cmd_ExecuteSingleCommand` then calls `SV_WaitServer`, tokenises the text
  again into `sv_cmd_args` and runs the entry of the same name in the server list.
- **An unknown command ends up in `ClientCommand`.** After `Dvar_Command` and `SV_GameCommand` decline it,
  `CL_ForwardCommandToServer` sends the text to the server, where `ClientCommand(clientNum)` compares
  `sv_cmd_args` against its own names (`say`, `mr`, `lui`, `follownext`).
- **The server has its own thread.** `ClientCommand` runs there, so a console command that touches server state
  has to be a server command or go through `Cbuf_AddCall`, which also waits for the server.
- **The ship build never had `quit`, `map`, `map_restart`, `fast_restart`, `vstr`, `kick` or the cheats.** Their names
  are not in the binary, on PC or Xbox, apart from a `map %s` the `StartServer` script still sends. `exec`
  (`Cmd_Exec_f`, `0x14043CB30`) and `wait` (`Cmd_Wait_f`, `0x14043D980`) do exist, though no code reference shows where
  they are registered, so list what is there at run time with `cmdlist`.
- **A restart is two flags that `SV_Frame` polls.** `SV_RequestMapRestart` is inlined into `SV_FastRestart`, which
  sets `sv_map_restart` (`0x144F1DB44`) and clears `sv_loadScripts` (`0x144F1DB48`); `SV_CheckLoadGame`
  (`0x1404B2790`) picks them up on the next server frame. Setting `sv_loadScripts` afterwards turns the fast
  restart into a full `map_restart`.
- **`Com_Quit_f` is still in the binary** (`0x140459C60`). Closing the window queues it with `Cbuf_AddCall`.
- **A map only starts for the host of a lobby party.** `SV_StartMapForParty` (`0x1404B35D0`, once labelled
  `DSGame_StartMap`) called at the main menu crashes inside the protected section (`0x149DFDD67`) unless
  `Party_AreWeHost(&g_lobbyData)` holds. `CL_Live_StartPrivateMatchHost`, the `xstartprivatematch` command, makes
  it hold at once; `xblive_privatematch` alone does not.
- **`UI_Map` is the engine's own way to start a map that is not preloaded.** The `StartServer` menu script copies
  `ui_gametype` into `g_gametype` and queues `UI_Map` (`0x140502070`) with `Cbuf_AddCall`; it syncs the asset
  database and starts `ui_mapname`. The lobby goes through `Party_Map` instead, with the map already loaded.
  `map` in the command component takes the first path, and works from the menu, the lobby and a running match.
- **`CL_Live_StartPrivateMatchHost` resets `ui_gametype` to the lobby's game type.** The optional game type argument of
  `map` is written after the party is hosted, or the match starts with the previous mode.
- **`xpartygo` waits for the lobby session.** It does nothing until `Lobby_GetSession()->dyn.keysGenerated` is
  set, which is why typing it right after `xstartprivatematch` has no effect.
- **The cheat flags survive.** `gentity_s.flags & 1` is god mode and `& 2` demigod (`G_Damage`);
  `gclient_s.flags & 1` is noclip and `& 2` ufo (`ClientEndFrame`). There is no `sv_cheats` dvar to gate them.

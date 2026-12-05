# Player name

`games/iw6/src/components/name.cpp` makes the `name` dvar the player's name, as iw6-mod does.

- **The stock `name` dvar is never read.** `CL_InitOnceForAllClients` (`0x14030B870`) registers it as
  `Unknown Soldier` with `user_info`, and `Dvar_InfoString` then replaces the `name` key of the userinfo with
  `Live_GetLocalClientName` (`0x1405464A0`). That function returns a 32-character buffer (`0x147A0BBA4`) which
  `Live_Frame` refills every frame with `Com_CleanName` (`0x14053DD80`) of the Steam persona name.
  `Party_FillInOurMemberInfo`, `PartyUI_GetLocalClientName`, the playercards and LUI call the same function, so the
  component detours it to return the dvar and the name changes everywhere at once.
- **The dvar defaults to the Steam name and is archived.** `LiveSteam_Init` creates the `IWSteamClient` (880 bytes, its
  pointer `g_steamClient` at `0x147C8CFF0`) before the client registers its dvars, and the constructor (`0x1405CFA60`)
  copies `ISteamFriends::GetPersonaName` to offset 466. The override cleans that field as `Live_Frame` does.
  `LiveSteam_GetPersonaName` (`0x1405D2460`, name made up here) copies the same field out, but it also looks
  `fonts/normalfont` up in the asset database, so the component reads the field itself.
- **A rename reaches a running match.** Setting a `user_info` dvar resends the userinfo, and `SV_UpdateUserinfo_f`
  (`0x1404B37A0`) hands it to `ClientUserinfoChanged`, which strips colour codes and keeps 16 characters. iw6-mod
  turns `SV_UpdateUserinfo_f` into a `ret` (`0x140470300` of the older build) to block that; here it is left alone,
  and `name` typed during a match renames the player at once. `Party_FillInOurMemberInfo` copies 32 characters of
  the dvar unchanged.

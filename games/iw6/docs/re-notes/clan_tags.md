# Clan tags

`games/iw6/src/components/clan_tags.cpp` puts the custom clan tag back where the console shows it, and
`games/iw6/embedded/custom_scripts/clan_tags.lua` gives LUI the console's handling of it. The tag itself is the stock
profile setting `clanPrefix`, set from Customize Appearance > Clan Tag.

- **PC dropped the custom tag, not the elite one.** `clientState_s` has no `clanAbbrev`, `Dvar_InfoString`
  (`0x14045BE70`) no longer sends one, `Party_FillInOurMemberInfo` (`0x140321240`) clears the member's, and the
  in-game branches of `CL_GetClientNameColorize` (`0x1403133F0`) and `CL_GetClientNameAndClanTagColorize`
  (`0x140313170`) copy the bare name. The elite tag survives everywhere: userinfo `ec_usingTag` and `ec_TagText`,
  which `ClientUserinfoChanged` copies into `clientState_s` (both are in `clientStateFields`), the member info,
  `clientInfo_t` in `cg.bgs` and the lobby's Lua calls.
- **A PC tag is a style and a text.** `use_elite_clan_tag` is 1 for a plain `[TAG]`, 2 for yellow `^3` and 3 for
  red `^1` (Xbox: 1 yellow, 2 red, the custom tag apart); `0x1405DF810` picks 1 to 3 from account flags. Every
  sender reads it through `GamerProfile_GetUsingEliteClanTag` (`0x1403171E0`) and
  `GamerProfile_GetEliteClanClanTagText` (`0x140316F50`), so the component answers plain and `clanPrefix` there
  when no elite tag is in use, and the custom tag reaches userinfo, the lobby, playercards and every other client like
  an elite tag. `GamerProfile_GetClanName` (`0x140316D00`) reads `clanPrefix` and returns nothing for a player
  banned from clan tags (`FEATURE_BAN_CLAN_TAGS`, 6), as the elite text does.
- **PC prints bare names in game where the console adds the tag.** The component restores five functions: the two
  `CL_GetClientName*` functions (`CG_Obituary` and the overhead names), `LUI_PushPlayerName` (`0x1402239D0`,
  every LUI `Game.GetPlayerName` and `GetPlayerScoreInfo` name: killfeed, scoreboard, killcam), `ClientScr_GetName`
  (`0x1403CD8B0`, script `player.name`) and the entity case of `Scr_ConstructMessageString` (`iprintln` with a
  player). On PC, `ClientScr_GetName` only adds the name offset to its client pointer and tail-calls `Scr_AddString`.
  In `Scr_ConstructMessageString`, `rbx` holds the entity at the `va("%s^7", name)` call (`0x1404130CB`). Xbox writes `[TAG]Name`,
  or `[^3TAG^7]Name` for an elite tag; the C functions reset to the colour their caller passes.
- **Some LUI only splits or strips the tag on console.** The killcam and spectator playercards move a leading `[...]`
  to their clan tag line, and the score list (tags under seven characters) and splash cards drop it, each behind
  `Engine.IsConsoleGame()`. In `KillCamHud`, `SpectatorHud`, `ScorelistHud` and `SplashesHud` that call
  decides nothing else, so the script gives those module tables an `Engine` whose `IsConsoleGame` is true.
  `LockTable` only adds a `__newindex`, so `rawset` still writes a module table.
- **Customize Appearance lists Clan Tag only on console.** `fields_vlist` checks `Engine.IsConsoleGame()` once
  while `cac_customize_main` builds; the PC's other calls in `CacCustomize` steer mouse focus and button prompts,
  so the script only answers true while that definition runs. `Engine.OpenScreenKeyboard` opens the PC text popup,
  `SetAndEnableCustomClanTag` (`UI_ClanKeyboard_callback`, `0x14051FB10`) strips spaces, rejects names the local
  filter flags ("Text prohibited due to profanity", which also catches substrings such as `UNT`) and turns `^`
  into a space.
- **`GetPlayerCardClientData` (`0x1404EDDE0`) is only reached from the old menu expressions.** It would style any
  non-zero tag as elite yellow, but LUI builds its playercards from `Lobby.GetMemberClanTag` and the score info name.

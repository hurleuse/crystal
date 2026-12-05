# Quirks

## Things that will mislead you

- **gsc-tool's tables list builtins the MP build never registers.** `MagicGrenade` and `MagicGrenadeManual` are among
  them: the call jumps to an empty slot of the builtin table and crashes. Check that a stock MP script calls a builtin
  before relying on it.
- **Xbox layouts are not PC layouts.** Pointers are 4 bytes there, and the PC build can have extra fields: `dvar_t` is
  96 bytes on PC with a function pointer before `hashNext` that the Xbox type lacks. Take field names from Xbox,
  offsets from PC, and pin layouts that matter with a `static_assert`.
- **Constants differ between platforms.** The script token for `main` is `0x4FDE` on Xbox and `0x4FDD` on PC, and
  `ASSET_TYPE_LUA_FILE` is 49 on Xbox and `0x36` on PC. Read ids from PC call sites, or from gsc-tool's `iw6_pc`
  tables.
- **A name in the PC dumps can be wrong.** `GScr_LoadLuiFile` carried the label `ScrCmd_PlaySoundAsMaster`,
  `LUI_ReportMemoryUsage` the label `Com_ExecStartupConfigs` and `G_GetOrigin` (`0x14041E2E0`, which reads
  `r.currentOrigin`) the label `G_GetVelocity` until they were corrected. Check a name against the
  strings the function references and against its Xbox counterpart.
- **Identical functions are folded on PC.** An empty function such as `LUI_CoD_DestroyVM` shares its address with
  every other empty one, so it cannot be given a single name.
- **The newest build inlines.** `GScr_LoadLevelScript` is folded into `GScr_LoadScripts` there, and
  `Scr_LoadScriptInternal` into `Scr_LoadScript`. A missing name does not mean the function is gone; check the old
  build.
- **Some functions are virtualised.** `Com_Error` decompiles to a single jump into the protected section. It is still
  callable at its original address; only its body is unreadable.
- **`__usercall` in the decompiler is usually an artefact.** `Dvar_RegisterInt` and `Dvar_RegisterFloat` show it but
  follow the normal x64 convention. Read the prologue disassembly before believing an odd register assignment.
- **Small constant arguments are often `lea`.** `lea ecx, [r8+2Ch]` loads asset type `0x2D`, so searching call sites
  for an immediate misses them.
- **`strings.txt` lists nothing under four characters.** `map` never matches there; search the listing for the
  quoted text instead (`-r "'map',0"` on PC, `-r '"map"'` on Xbox), which finds it wherever IDA made it a string.
- **A name target matches anywhere in the name.** `Stance` also finds `Distance` and `Instance`; anchor it with `^`.
- **The PC dumps have no contents for writable data.** They come from memory dumps, and what the session wrote is
  left out. A table in `.data` shows its pointers and nothing else; its Xbox counterpart has the values.

## Engine facts that are easy to miss

- **Script bytecode must live in the 2 MB script pool** (`PMem_GetScriptMemory`). Cross-file calls are 22-bit relative
  offsets and `Scr_GetFunctionHandle` returns 0 for code outside the pool.
- **Stock scripts are named by path or by decimal token id.** `"1467"` is `maps/mp/gametypes/_callbacksetup`.
- **`DB_GetRawBuffer` always inflates on PC.** A buffer with `compressedLen == 0` comes back empty unless the call is
  intercepted, which the gsc component does.
- **`require("a.b")` finds the `LuaFile` asset `ui/a/b.lua`, then `ui_mp/a/b.lua`.** `LuaCoD_VmLoader` walks
  `package.path` and asks `DB_FindXAssetHeader` for each candidate.
- **The Lua VM compiles source.** `hks::CompilerFunc` treats a chunk that does not start with `0x1B` as source, and
  only a VM in `HKS_BYTECODE_SHARING_SECURE` refuses it. `LUI_CoD_CreateVM` asks for `HKS_BYTECODE_SHARING_ON`.
- **`LuaCoD_FFReader` never reports the end of the stream.** It returns the whole asset on every call, which the
  bytecode loader tolerates and the lexer does not. Source has to go through `hksi_hksL_loadbuffer`, which is what
  the `hks_load` hook in `games/iw6/src/components/lui.cpp` does.
- **LUI prints go nowhere in the ship build; `games/iw6/src/components/prints.cpp` sends them to the log.**
  `LUI_Interface_DebugPrint` (`0x14021CF90`: a format and its arguments) is behind the Lua function `DebugPrint`
  and the engine's own start-up and menu stack lines, and `LUI_Error`, `LUI_LoadLuaFile` and the font and material
  registration write their warnings piece by piece to another sink (`0x14021E640`: one string, name made up
  here). Both are empty. The second is three bytes of `retn 0`, too short for a detour, so `memory::reroute`
  writes a 12-byte absolute jump over it and the padding before the next function. The game's `printf`
  (`0x140191ED0`), which `hks::base_print` and `hksDefaultErrorFunction` call, goes the same way.
- **`lui.lua` empties `print` and `printf` unless `Engine.IsDevelopmentBuild()`.** The embedded
  `custom_scripts/print.lua` defines `print` again, over `DebugPrint`.
- **A loader that fails drops its message**, so log the string on top of the Lua stack wherever a load or
  `lua_pcall` can fail.
- **`LUI_CoD_Init` builds a fresh VM every time it runs.** Frontend and in-game do not share one, so whatever was
  loaded into the previous VM has to be loaded again.
- **The Lua heap is fixed: 7 MB, plus 3 MB in the frontend.** Stock bytecode runs in place from the fastfile, while
  a script compiled from source is allocated on that heap.
- **The immediate context is shared between threads under a mutex.** `R_AcquireDeviceLock` and
  `R_ReleaseDeviceLock` (names made up here; the Xbox build has no counterpart) wrap `dx.deviceMutex` and are
  recursive.
- **`R_Shutdown(1, …)` destroys the window, the device and the device mutex; `R_ResetDevice` only recreates the swap
  chain.** Anything holding a device reference has to let go when the window is destroyed, and nothing may keep a
  back buffer reference across frames.
- **The engine caches the bound render targets.** Restore whatever `OMSetRenderTargets` changed before returning to
  game code.
- **`GfxWindowTarget` is 32 bytes on PC**, with the depth-stencil texture between the swap chain and the size.
- **`Com_Printf` is compiled out of the ship build**, format strings included, so commands such as a bare dvar name
  print nothing. What is left is `CL_ConsolePrint` and `CL_ConsolePrint_AddLine`, which take the on-screen messages
  (game messages, subtitles, chat). Their text carries `^0` to `^9` colour codes and icon escapes: `^`, a byte 1 or
  2, width, height, name length, material name.
- **`MainWndProc` presents too.** `RB_SwapBuffers` posts message `0x400` when the fullscreen state is stale, and the
  window procedure then takes the device lock and calls `Present` on the main thread.
- **PC throttles `SCR_UpdateScreen` outside a match.** The function (`0x140312EA0`) returns without drawing unless
  16 ms have passed since the last refresh while `connectionState` is below 8, and 33 ms at 8 and 9; from
  `CA_ACTIVE` (10) on it always draws. The Xbox function has no such check. `scr_update_screen_frontend_throttle`
  jumps over it, which leaves `com_maxfps` as the only cap in the menus and while loading; iw6-mod patches the same
  branch at `0x1402CF58B` of the older build.
- **`PMem_BeginAlloc` and `PMem_Free` act on both memory pools and assume last-in-first-out order.** Freeing a named
  allocation out of order releases whatever was allocated after it.

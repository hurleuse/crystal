# Script builtins

`games/iw6/src/game/gsc.hpp` adds functions and methods to GSC. A builtin is a static function of a component's
`Builtins` facet, named after the builtin: its parameters are the script arguments, its return value is the script
result, and a first parameter of type `game::Gentity&` makes it a method. Scripts compiled from the `crystal` folder
call them by name. `gsc::call(self, "<script>::<function>", arguments...)` goes the other way and runs a function of a
`custom_scripts` script on an entity or on `gsc::level`.

- **C++ calls a script function by starting a thread on it.** `Scr_ExecEntThread` (`0x140418F40`: entity, handle,
  parameter count) and `Scr_ExecThread` (`0x14047C080`, with the level as `self`) run the function at once, up to
  its end or its first wait, and return a thread id that `Scr_FreeThread` releases. The parameters are pushed last
  first, as for a notify. So a menu action needs no thread waiting for a notify in the script, and what the function
  did before its first wait has happened when the call returns.
- **A handle is an offset into the program buffer.** `Scr_ExecThreadInternal` adds it to `scrVarPub.programBuffer`
  (`0x144E8BFF0`). `Scr_GetFunctionHandle` only resolves names while scripts load: it reads
  `scrCompilePub.scriptsPos`, which `Scr_EndLoadScripts` clears. gsc-tool's assembly gives every function its offset
  in the script's bytecode (the first byte is an `OP_End`, so offsets start at 1), and the engine runs that bytecode
  where the gsc component placed it, so the component records `placed + offset - programBuffer` for every function of
  a `custom_scripts` script as it compiles it. `main` and `init` are started from the same table.
- **A struct is pushed as an array keyed by member name.** `Scr_AddArrayStringIndexed` (`0x14047B770`) adds the value
  on top of the stack to the array under a string key. The array takes its own reference to the key
  (`GetNewVariableIndexInternal3`), so the reference `SL_GetString` gave is released afterwards, as for a notify.
- **Text passed to `Scr_AddString` ends at the first NUL.** The C++ bridge passes terminated storage directly.
  A counted slice of a larger string needs a terminated copy so the engine stops at the slice boundary.
  For interned player-data path keys, the release size is the byte length of the prefix passed to `SL_GetString`
  plus its terminator. The bridge saves that size with the handle before handing the keys to a caller.
- **A builtin call is an index into a table.** Bytecode carries a 16-bit id and `VM_Execute` calls
  `g_scr_func_table[id - 1]` (`0x14481C780`, 605 slots) or `g_scr_meth_table[id - 0x8000]` (`0x14481DA70`, 1070
  slots) with no range check. The engine has no names for them; the names are gsc-tool's `iw6_pc` tables.
- **The stock tables are full and are filled again on every load.** `Scr_BeginLoadScripts` clears both and runs
  `Scr_GetFunction` and `Scr_GetMethod`, which in this build ignore their arguments and call `Scr_RegisterFunction`
  for every `{id, function, type}` entry.
- **Each table is referenced twice, by an image-relative displacement.** The store in `Scr_RegisterFunction` and the
  call in `VM_Execute`; `scr_function_table_references` and `scr_method_table_references` in `game.hpp` are those
  operands. The gsc component points all four at one table of 65536 slots indexed by id, so the engine registers its
  own builtins into it and custom ones take ids counting down from `0x7FFF` and `0xFFFF`.
- **The table has to sit within 2 GB of the image base**, and SafetyHook's allocator only finds room for blocks up to
  64 KB there. `memory::allocate_near` reserves anything larger.
- **A method gets a `scr_entref_t` in `ecx`**: the entity number in the low word and the class in the high word,
  where class 0 is a `gentity_s`. The VM only dispatches a method on an entity object; `level` or a struct is an
  error before the call.
- **The first `Scr_Add*` drops the parameters.** They are read by index while `scrVmPub.outparamcount` holds them,
  and every adder clears them before it pushes, so read all arguments before returning anything.
- **The getters do not convert much.** `Scr_GetInt` takes only an integer, `Scr_GetFloat` an integer or a float;
  `Scr_GetString` casts numbers and vectors. A missing parameter is an error, not undefined.
- **A script error is a `longjmp` and has no message.** `Scr_Error`, `Scr_ParamError` and `Scr_ObjectError` are gone
  from the ship build; what is left is `Scr_ErrorInternal` (`0x14047C000`), which jumps back into `VM_Execute`. The
  thread is not ended: the failed call yields undefined and the script carries on with the next statement.
  `gsc::error` logs its message first. The jump crosses the frames of the builtin, so raise it (`take<T>` included)
  before a local with a destructor exists.
- **Every script error lands in one place in `VM_Execute`, and the gsc component logs it there.** `Scr_ErrorInternal`
  and its copies inlined into the getters jump to the `setjmp` at the top of the VM loop (`0x14047E22E`), whose
  handler (`0x140480B3F`) calls `LargeLocalResetToMark` (`0x14052DFA0`) before it cleans up by opcode. The component
  hooks that call (`0x140480B61`) and reports before it. `scrVmPub` (`0x144EB0010`) then still holds the
  parameters of a failed builtin (`top`, `outparamcount`), and the current function stack (`0x144EBC788`) the
  position, which the VM stores behind the opcode byte of every instruction. A pointer parameter is named by
  `GetObjectType` (`0x140477520`). The types are what the getters left: `Scr_CastString` (`0x140478340`) turns a
  number or vector it reads into a string in place and clears a value it cannot cast, so the parameter that failed a
  string read shows as undefined. The stock scripts raised no error in a private match with a bot, so nothing is
  filtered.
- **A position is named from gsc-tool's assembly.** The component keeps the assembly of every script it compiles,
  where each instruction has its offset and its source line, and disassembles a stock script the first time a
  position falls into its `ScriptFile::bytecode`, which the engine runs in place; `DB_EnumXAssets_FastFile`
  (`0x140364550`) finds it. The byte before a position lies in the instruction that was running, or in the call a
  frame returns to. `replace_function` names the script of its target before it patches it, because the
  disassembler cannot read on through the jump.
- **The frame slots only hold return positions inside one `VM_Execute`.** `scrVmPub.function_frame_start` has 32
  slots of 40 bytes on PC; a call saves its return position in the current slot and pushes the next. `VM_Execute`
  (`0x14047E00F`) itself stores the position a thread starts or resumes at when it is entered, and the slot under
  that one is the unused top slot of the thread it interrupted, whose position is in a local of the outer call. So
  the trace walks down only while a slot's position follows an `OP_Script…` call, which ends it at the erroring
  thread's own entry.
- **A link error names nothing.** `Scr_EmitFunction` (`0x140471B50`) drops with a bare "unknown function" when the
  called file is loaded and lacks the function, and `LinkFile` (`0x140471970`) ends the process through
  `CompileError2` (`0x140473030`, a `Sys_Error`) when the file never loads. Mid hooks at the three sites
  (`scr_link_failures`) take the position of the call's operand from a register and log the call and its place.
  The drop returns to the main menu when the map was started there; during a map change from a running match the
  engine then crashes in `SV_StreamSync_ClientFree` (`0x1404CB4F7`, `G_GetClientState` returns null), with or
  without the hooks.
- **PC has no `Scr_GetFunc`.** The getters sit in alphabetical order and leave no room for it. `Scr_GetVariable`
  (`0x14047CD50`) returns the raw `VariableValue` (16 bytes, type at offset 8); a function pointer is type 9 and holds
  the absolute position of its first opcode, inside the program buffer like every other script's code.
- **`replace_function(target, replacement)` writes a jump over the start of `target`.** `OP_jump` is one opcode byte
  (`0x76` in iw6 PC) and an unaligned `i32` counted from the end of the instruction, so the patch takes five bytes and
  every caller, local calls in the same file included, lands in the replacement's prologue. Both functions need the
  same parameters, and `target` must be at least five bytes long. Stock code is not reloaded between levels, yet
  `ProcessScript` (`0x14047B0C0`) walks it in place on every load, opcode by opcode, taking each called name from the
  stack buffer. A jump left over a function start puts that walk out of step and `LinkFile` stops with "unknown
  function". So each patch is a `memory::Patch` that `Scr_FreeScripts` drops, and the embedded scripts reapply their
  replacements from `init` on every load.
- **`custom_scripts/game_settings.gsc` replaces `maySpawn` in `_playerlogic.gsc`** with its lives check alone: a player
  may spawn unless the mode has lives, they are spent and `gameHasStarted()`. Gone are `level.disableSpawning`,
  team kill punishment and the late comer rule of S&D, S&R and Siege (`level.allowLateComers`).
  `maps\mp\_utility` calls `maySpawn` itself, so `_playerlogic` is loaded in every mode, Extinction included.
- **`custom_scripts/class_change.gsc` replaces `watchForClassChange` in `_menus.gsc`** so a class picked while alive
  is given at once. Stock gives it only while `level.inGracePeriod` holds and `hasDoneCombat` is clear, and otherwise
  prints `MP_CHANGE_CLASS_NEXT_SPAWN`. `giveLoadout` already handles a class change mid-life: earned killstreaks move
  to the gimme slot. A player controlling a remote killstreak still waits for the next spawn, because `giveLoadout`
  takes every weapon, the remote's included. Picking the current class gives it again; bots and `callback` choices
  keep the stock path. `_playerlogic` calls into `_menus`, so it is loaded in every mode too.
- **`custom_scripts/game_settings.gsc` skips the prematch countdown and sets the grace period.**
  `Callback_StartGameType` sets `level.prematchPeriod`, `prematchPeriodEnd`, `gracePeriod` and `inGracePeriod` after the
  custom `init` has run and then threads `startGame`, which reads them at once, so `init` cannot set them. `startGame`
  calls `level.customprematchperiod` in place of `prematchPeriod()` when it is defined, and only Extinction defines it;
  the script installs one that zeroes the prematch pair, sets the grace pair from the `game_settings()` builtin and
  calls the stock `prematchPeriod()`, whose skip path still unfreezes the players. `gracePeriod()` then counts
  `inGracePeriod` down once a client is active.
- **A private match takes its rules from match rules data.** `initializeMatchRules` sets the watched dvars from
  `GetMatchRulesData`, and `getWatchedDvar` prefers `level.overrideWatchDvars`, so typing `scr_sd_numlives` changes
  nothing; a map started with the `map` command keeps the lobby's last rules (unlimited lives after TDM).

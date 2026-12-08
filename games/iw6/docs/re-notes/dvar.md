# Dvars

`games/iw6/src/game/dvar.hpp` reads, writes and overrides dvars; `games/iw6/src/components/dvar.cpp` installs the
registration hooks.

- **`DvarType`, `DvarValue` and `DvarLimits` share their member names.** Every type has a member of its own name in
  both unions, `DvarUnbounded` where the engine keeps no limits, and the rest is derived from that by reflection:
  `dvar::get<T>` and `dvar::set` take any `T` that `DvarValue` has a member of, and
  `dvar::Definition<Kind>` is the flags, value and limits of one type. The engine's own `DvarLimits` only has
  `enumeration`, `integer`, `value` and `vector`.
- **All ten `Dvar_Register*` functions funnel into two internal entry points.** `Dvar_RegisterVariant` is inlined into
  every typed register function (`Dvar_RegisterBool` at `0x1405362A0`, `Color` at `0x140536380`, `Enum` at
  `0x140536580`, `Float` at `0x140536680`, `Int` at `0x1405367B0`, `String` at `0x140536BB0`, `Vec2` at `0x140536C80`,
  `Vec3` at `0x140536DA0`, `Vec3Color` at `0x140536ED0`, `Vec4` at `0x140536FF0`), and each one calls `Dvar_RegisterNew`
  (`0x1405368A0`) when the name is absent or `Dvar_Reregister` (`0x140537130`) when it already exists. Detouring those
  two covers every dvar registration in the binary for overrides. Callers still pass the description string as the last
  argument of each typed `Dvar_Register*` function, but `Dvar_RegisterNew` and `Dvar_Reregister` do not take or store
  it, so `dvar.cpp` also detours the ten typed functions to record non-external dvar descriptions for the console.
- **`Dvar_RegisterVariant` picks the entry point by looking the name up.** It uses `Dvar_FindMalleableVar`
  (`0x1405354D0`; `Dvar_FindVar` is a thunk to it) and calls one of the two entry points. The engine also ORs the
  flags into the calling thread's `dvar_modifiedFlags` (offset 148 of its TLS block).
- **Dvars set before registration arrive as external strings.** Configs and `Dvar_SetCommand` create missing names via
  `Dvar_RegisterString` with `DvarFlags::external` (`0x100`). When the engine later registers the real dvar, it enters
  `Dvar_Reregister`, which gives the dvar its explicit type, takes the registered value as the reset value and keeps
  the earlier string as the current value, clamped to the new limits. An archived external dvar (`0x101`) is reset to
  the default instead when the real registration is `cheat` or not `archive`. Registering a name that already has its
  explicit type only ORs the flags in.
- **An override is a patch that runs inside those two hooks.** It sees the type, flags, value and limits the engine
  asked for and skips `DvarFlags::external` calls, so it changes the default while a value from the config still
  wins. An override has to exist before the engine registers the dvar; a `Dvars` facet entry is installed at
  `post_unpack`, early enough: the list is not locked, and a later registration no longer reads the value or limits.
- **`dvarPool` (`0x147835260`) is tamper-checked around every write.** `Dvar_RegisterNew`, `Dvar_Reregister`,
  `Dvar_SetVariant` (`0x1405382B0`), `Dvar_AddFlags` (`0x140534D50`) and `Dvar_SetFlags` (`0x140537AF0`) bracket writes
  to a `dvar_t` slot with the memory-guard pair at `0x14017ACE0` / `0x14017AAF0`. Mutate dvars through those engine
  functions rather than writing fields directly.
- **`Dvar_SetVariant` drops what it does not accept without a word.** A value outside the limits is ignored (an
  enumeration falls back to its reset value), and so is a write from a source other than `internal` to a
  `write_protected` or `read_only` dvar, or to a `cheat` one while cheat protection is on.
- **`DvarValue` and `DvarLimits` are passed by value as 16-byte aggregates.** On Windows x64 both are passed via hidden
  pointer, so `Dvar_RegisterNew`, `Dvar_Reregister` and `Dvar_SetVariant` match their Xbox signatures directly in C++.
- **`Dvar_ForEach` holds the registry's read lock while it calls back.** `Dvar_RegisterNew` waits for the readers to
  leave, so registering a dvar from the callback never returns. `dvar::all` copies the pointers out first.
- **PC has no `Dvar_DisplayableResetValue`.** `0x1405353A0`, once labelled that, reads `latched` and is
  `Dvar_DisplayableLatchedValue`. Print a default with `Dvar_ValueToString` (`0x140538E80`) and `dvar->reset`.
- **The PC build still has `Dvar_AddCommands` at `0x14045BBE0`** (`toggle`, `togglep`, `set`, `seta`, `reset`,
  `setfromdvar`); the symbol previously labelled `Dvar_AddCommands` at `0x1405E7CA0` is `Facebook_RegisterCommands`.
- **`com_maxfps` is registered as 85 in 0 to 100 with no flags** (`Com_RegisterDvars`, `0x140458DC0`), and 0 is no cap.
  Its reader, `Com_Frame_Try_Block_Function` (`0x140458230`), is virtualised, so the cap was measured instead:
  `games/iw6/src/components/frame_rate.cpp` overrides it to 60 in 0 to 1000, and the main menu then ran at 63 frames a
  second for 60, 240 for 250, 475 for 1000 and 680 for 0. The override also archives it, so a value typed in the console
  is written to `config_mp.cfg` and survives a restart.

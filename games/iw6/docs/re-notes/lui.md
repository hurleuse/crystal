# Lua builtins

The mod adds no Lua functions of its own. These are the engine facts a C function registered for LUI has to respect.

- **`LUI_CoD_RegisterModules` (`0x140241F70`) registers the stock tables**, `Engine`, `Friends`, `Lobby`, `Game` and
  the rest, for every VM `LUI_CoD_CreateVM` makes: the frontend's at start and a new one whenever a map loads, after
  `LUI: Shutting down...`. A module registered right after them, before `LUI.lua` runs, is visible to stock and
  custom scripts alike.
- **`luaL_register` (`0x1401E5850`) is `hksI_openlib` without upvalues.** It takes the table from `_LOADED` or creates
  a global one, sets a C closure for each `luaL_Reg` (16 bytes on PC, name then function, ended by a null name) under
  the name `<table>.<function>`, which error messages and tracebacks show, and leaves the table on the stack for the
  caller to pop.
- **`lua_pushnumber`, `lua_pushboolean`, `lua_pushnil`, `lua_gettop` and `lua_settop` are inline in the HKS headers**,
  so the PC build has no copy of them. Stock `LUI_LuaCall_*` functions write a 16-byte `HksObject` (type at 0, value at
  8) at the API stack's `top` (`lua_State` + `0x48`, `base` follows) and advance it. A number
  is a 32-bit float, so an integer above 2^24 loses precision.
- **Arguments go through the engine's checks.** An integer goes through `luaL_checkinteger` (`0x1401E4EF0`), a float
  through `luaL_checknumber` (`0x1401E4F80`), a string through `luaL_checklstring` (`0x1401DD1D0`) and an enumeration
  through `luaL_checkoption` (`0x1401E5010`) with its enumerator names. A number passes for a string and a numeric
  string for a number. A failed check raises `bad argument #1 to '<table>.<function>' (integer expected, got string)`.
- **A Lua error is a `longjmp` that runs no destructors.** `hksi_hks_error` (`0x1401DC160`) jumps to the innermost
  protected call; without one, `hksDefaultPanic` (`0x1401D8910`) prints a traceback and ends in `__debugbreak`. So a
  C function reads every argument into a value without a destructor, a string as a view of the Lua string, and
  raises its error through `luaL_error` (`0x1401DD2D0`) only once its own locals are gone; the engine appends a
  traceback.

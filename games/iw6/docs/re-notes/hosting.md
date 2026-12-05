# Hosting

`crystal.exe` loads `iw6mp64_ship.exe` into its own process with `LoadLibrary` and calls its entry point;
`libs/loader/src/loader.cpp`. It has to sit in the game folder, where the game's DLLs are found.

- **The Windows loader does half the work for an executable loaded as a library.** It maps the image and registers
  the unwind tables, so exceptions and stack walks work, but it binds no imports, allocates no static TLS and runs no
  TLS callbacks. The image has relocations and no `DYNAMIC_BASE`, so it lands on `0x140000000` when that is free;
  the host leaves it free because ASLR moves the host itself.
- **Static TLS is `0xE0` bytes with 16-byte alignment, the index is at `0x1497B5638`.** Game code adds fixed offsets
  to the block that index selects (`dvar_modifiedFlags` at 148, the thread's `bgs_t` at 16). Only the loader hands
  out blocks, so the game shares the host's: its data lies at the front of that block and its initial values are
  copied into the host's template, which every later thread starts from.
- **The only TLS callback belongs to the protection.** `j_TlsCallback_0` (`0x140744EAC`) jumps to the stub at
  `0x140052906`, which the entry point (`0x140745624`) calls again before `__scrt_common_main_seh`. The host calls it
  for process attach and passes thread attach and detach on from a TLS callback of its own.
- **`GetModuleHandle(nullptr)` has to return the game.** `CreateWindowExA` for the `IW6` class, `LoadStringA` and
  `SetWindowsHookExA` take their instance from it. It reads `PEB::ImageBaseAddress`, which the host points at the
  game. `GetModuleFileName(nullptr)` still names the host.
- **A component replaces an import by declaring it.** A struct named `Imports` inside the component holds static
  functions, and each takes the place of the game's import of the same name, whichever DLL it comes from. The host
  panics at start when two components replace the same one, and logs what it replaced. A replacement only sees calls
  made through the import table, not ones through `GetProcAddress`.
- **Game and host share ucrtbase.** The game registers more than a hundred `atexit` handlers through `_crt_atexit`
  while it starts, and closing its window ends in `exit`. `libs/loader/src/loader.cpp` replaces both imports so the
  mod's own destructors never run.
- **`SteamAppId=209170` in the environment stands in for a launch through Steam.** `LiveSteam_Init` (`0x1405D2620`,
  name made up here) then gets a working `SteamAPI_Init` and the overlay. With Steam closed the process quits and
  Steam starts instead; `Sys_LaunchThroughSteam` (`0x1405D2AE0`, name made up here) builds the
  `steam://run/<app id>` link for `ShellExecuteA`.

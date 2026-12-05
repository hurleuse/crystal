# Testing in game

Recipes for checking a change in the running game without anyone at the keyboard. Throwaway probes named here
(`zz_*` files, temporary console commands) are removed before committing and deleted from the game folder afterwards.

## Launching

- **The mod is `crystal.exe` next to `iw6mp64_ship.exe` and hosts the game itself** (`libs/loader/src/loader.cpp`). Start it with the game folder as working directory, from
  PowerShell: `Start-Process -FilePath <game folder>\crystal.exe -WorkingDirectory <game folder>`. A `steam://` launch
  starts the stock game without the mod. Never put a `d3d11.dll` in the game folder; the game would load it.
- **Steam has to be running first.** Without it the process quits after a few seconds and Steam opens instead. Start it
  with `steam.exe -silent`, wait about 25 s, and `steam.exe -shutdown` afterwards if it was closed before.
- **The process is `crystal`.** Close the game with `quit` in its console, or from a PowerShell script file with
  `Get-Process crystal | ForEach-Object { [void]$_.CloseMainWindow() }` (a file, because Git Bash eats `$_`).
- **Check the build output for errors before copying the exe**, or the test runs the previous build.
- **`crystal.log` in the game folder is truncated on every launch.** Read it whole, or wait on text after a saved
  offset only when the file has not shrunk. A crash the log cannot show is in the Application event log
  (`Get-WinEvent`, provider "Windows Error Reporting" or "Application Error").
- **Started from a script, the game is not the foreground window, and it draws nothing until it is.** The log and
  script probes work without that; anything on screen (the mod menu, the console, a screenshot) needs the window
  brought to the front first (`ShowWindow` restore, then `SetForegroundWindow` between an Alt key down and up).
- **Someone may be using the PC during a test.** Keep launches few and short.

## Before and after

- Back up `crystal/config.json` and `players2/` in the game folder once, before the first launch, and keep that copy
  apart; with the game closed after the last test, copy both back byte for byte. Never reset the config to defaults:
  it holds the user's own settings. Test runs rewrite `players2/config_mp.cfg`, and Game State saves and saved
  locations overwrite the user's.
- A running game rewrites `crystal/config.json` about once a second; quit it before editing that file.
- Raw scripts are read from `crystal/custom_scripts/` (`*.gsc`, `*.lua`, and stock replacements by asset path).

## Into a match

- `map <map> [game type]` (`map mp_prisonbreak sd`) starts a private match from any menu; `disconnect` returns to the
  Multiplayer menu and `map_restart` reloads custom scripts. A match started this way keeps the lobby's last rules: a
  probe script forces one with `level.overridewatchdvars["scr_" + level.gametype + "_numlives"] = 1;`, since typing
  `set scr_sd_numlives 1` does nothing.
- **From a script, host a party before the map.** `Engine.Exec("map mp_prisonbreak")` in the main menu runs
  `UI_Map` (`0x140502070`) and its `SV_StartMapForParty` (`0x1404B35D0`) on a party that does not exist, and the game
  crashes in `SV_StartMap`. A Lua probe that runs
  `Engine.Exec("wait 300; xblive_privatematch 1; xstartprivatematch; wait 700; map mp_prisonbreak dm")` reaches the
  match with no key input. The first `wait` is required: run straight from the script, the party commands crash the
  game about 170 ms after start. The second has to outlast the lobby creation, and the whole thing needs the frontend
  VM, so guard it with `if Engine.InFrontend() then`.
- With no key input at all, a probe `custom_scripts/zz_probe.lua` runs in the frontend VM and again in the match's,
  so one launch tests both. Without a `wait` the game dies about 170 ms after start (stock behaviour).
- Spawning: on the team and loadout screens, SendKeys `{ESC}`, `{ENTER}` (CHANGE TEAM), `{UP}` three times to
  AUTO-ASSIGN, `{ENTER}`, then `{ENTER}` on the loadout. From script:
  `self notify("luinotifyserver", "team_select", 1); wait 1; self notify("luinotifyserver", "class_select", 0);`, then
  `+enter;wait 10;-enter` to close CHANGE LOADOUT. Movement is frozen for about 5 s after spawning. A loadout
  without a team leaves the player spectating, and the mod menu then answers "Not Alive". A probe
  `custom_scripts/zz_probe.gsc` whose `init()` waits for `level waittill("connected", player)` can send both.
- Prison Break has no scriptables; test destructibles on Stormfront (`mp_fahrenheit`).
- Bots: the mod menu's Bots > Spawn Bot, or `gsc::call(gsc::level, "bots::spawn_bot", ...)`.

## Input

- **Commands press anything:** `+<key>`/`-<key>` for any key the engine can name (`+button_a`, `+dpad_up`,
  `+enter`, `+mouse1`), `gpad_ls <x> <y>`, `gpad_rs`, `gpad_lt <v>`, `gpad_rt` (no arguments lets go), the stock
  bind names (`+attack`, `weapnext`, `+actionslot 1`) and `echo` for a log marker, chained with `wait N` (frames).
  Typed into the console, start with a `wait` so the console has closed before the press.
- **The user plays with a controller.** With the gamepad scheme active, keyboard and mouse game binds do nothing;
  drive weapons and movement through the gamepad commands.
- **SendKeys** from a PowerShell script file (`[System.Windows.Forms.SendKeys]::SendWait`, tokens from `$args`) reaches
  the game through its real window messages. **Check that the foreground window is the game's before every batch**:
  a crash once moved focus to the editor and the remaining keys were typed into a source file. The process name is
  not enough, because the mod's log console is a window of `crystal` too: take the game's window from `EnumWindows`
  (the visible one of the process whose class is not `ConsoleWindowClass`) and compare it with
  `GetForegroundWindow`. Escape `+` as `{+}`, and keep text with a backtick inside the .ps1 file.
- **The console:** always send a complete line ending in `{ENTER}`; a line left open joins the next typed text and
  `{ESC}` does not clear it (`{BACKSPACE 60}` does). With autocomplete showing, the first `{ENTER}` only closes the
  popup: pause and send another. A stray `t` with the console closed opens the chat.
- Held keys (Tab for the scoreboard) and Space go through `keybd_event` with the `MapVirtualKey` scan code.
- **The mod menu:** `{INSERT}`, arrows, `{ENTER}`, `{BACKSPACE}`, or the same keys as commands from a probe
  (`+ins; wait 10; -ins; wait 60; +enter; wait 10; -enter`); its root rows follow `menu::Section` in
  `games/iw6/src/components/menu.hpp`. Close it before typing in the console. A row that edits a setting shows in
  `crystal/config.json` within a second, which checks the menu without a screenshot. Press Enter only where the mod
  menu is known to be open or inside a private match: in the frontend it would go to the game's own menu.
- **Screenshots:** `CopyFromScreen` on the game window's rectangle while it is the foreground window. Check one before
  every Enter in the frontend.

## Probing

- **Script probes:** a throwaway `custom_scripts/zz_probe.gsc` of plain functions that `iprintln` what they find, run
  with `gsc::call` from a temporary console command (`player::order` for the local player, `gsc::post` for
  `gsc::level`). Console lines reach `crystal.log`. A runtime error logs `script error at ...` with the call stack,
  and a failed link names the missing function; a link error during a `map` change from a running match crashes the
  engine (stock), so test those from the main menu.
- **Lua probes:** `print(...)` and `DebugPrint(text)` in a `custom_scripts` Lua script land in `crystal.log`.
  Errors inside LUI event handlers are silent: wrap suspect calls in `pcall` and print the result.
- **C++ probes:** a temporary component in `games/iw6/src/components/` (the CMake glob picks it up), or temporary console
  commands in the component under test that call its functions or edit `stored_settings()` directly, which beats
  driving the menu.
- **Memory:** game addresses are fixed (no ASLR), so a PowerShell `OpenProcess` + `ReadProcessMemory` (or
  `WriteProcessMemory`) at the absolute `game.hpp` addresses reads or fakes state without a probe.
- **Dead ends:** `magicgrenademanual` does not exist in MP and the call crashes the game; `SV_StartMapForParty` and
  `UI_Map` without a hosted lobby party crash it; `xpartygo` right after `xstartprivatematch` does nothing.

## Without the game

- `ctest --preset iw6` runs what the mod can check on its own: the settings file round trip and the embedded scripts
  through the script parser. A script with a syntax error fails there instead of in a match.
- Menu behaviour and drawing that do not depend on game state are tried in the harness and tested in `libs/gui/tests/`
  ([docs/architecture.md](../../../docs/architecture.md)).

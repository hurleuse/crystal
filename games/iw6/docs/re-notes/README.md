# Reverse engineering notes

What has been learned about the game binary, one file per subject, named after the component it serves. Read the
note for a subject before working on it; the rest can stay unread. Addresses are in
`games/iw6/src/game/game.hpp`, engine structs there and in `games/iw6/src/game/structs/`.

| Note | Code, a component under `games/iw6/src/components/` unless it says where | Subject |
| --- | --- | --- |
| [hosting](hosting.md) | `libs/loader` | Running the game inside the mod's process: imports, TLS, the module handle, Steam |
| [protection](protection.md) |  | The Arxan wrapper: what is encrypted, when it is decrypted, why its loops are left alone |
| [hooking](hooking.md) | `libs/memory` | When hooks install, reaching the original, call-site and mid-function hooks |
| [structs](structs.md) | `games/iw6/src/game/structs/` | Player, entity, server, client and asset structs, and where their globals are |
| [command](command.md) | `command.cpp` | Console and server commands, map start and restart |
| [dvar](dvar.md) | `dvar.cpp` | Dvar registration, overrides, limits and flags |
| [gsc](gsc.md) | `gsc.cpp` | GSC builtins, calling scripts from C++, script errors |
| [lui](lui.md) | `lui.cpp`, `prints.cpp` | What a C function registered for LUI has to respect |
| [scripts_and_input](scripts_and_input.md) | `command.cpp`, `binds.cpp`, `virtual_input.cpp` | Console lines as scripts, binds, pressed and held keys |
| [gamepads](gamepads.md) |  | libScePad and XInput pads, aim assist |
| [loading](loading.md) | `gpu_uploads.cpp`, `fast_files.cpp`, `apex.cpp`, `loading_screen.cpp` | The stalls of startup and map loading |
| [security](security.md) | `security.cpp` | Engine bugs that untrusted input can reach |
| [safe_area](safe_area.md) | `safe_area.cpp` | The safe area and LUI's coordinate space |
| [safe_mode](safe_mode.md) | `safe_mode.cpp` | The "Run In Safe Mode?" question |
| [stats](stats.md) | `stats.cpp` | Persistent player data and unlocks |
| [class_editor](class_editor.md) | `class_editor.cpp` | Classes in the persistent data: weapons, perks, streaks |
| [name](name.md) | `name.cpp` | Where the player's name comes from |
| [clan_tags](clan_tags.md) | `clan_tags.cpp` | The clan tag in the engine and in LUI |
| [bots](bots.md) | `bots.cpp` | Spawning, keeping and freezing bots |
| [players](players.md) | `players.cpp` | Team changes and saved slots of other players |
| [self](self.md) | `self.cpp` | God mode, ufo, ammo and saved locations |
| [game_state](game_state.md) | `game_state.cpp` | Saving and loading a player's and the world's state |
| [weapons](weapons.md) | `weapons.cpp`, `weapon_handling.cpp` | Weapon names, giving weapons, the weapon state machine |
| [weapon_sway](weapon_sway.md) | `weapon_sway.cpp` | Sway under a scope overlay |
| [weapon_editor](weapon_editor.md) | `weapon_editor.cpp` | Editing weapon and attachment assets |
| [killstreaks](killstreaks.md) | `killstreaks.cpp` | Strike packages and giving streaks |
| [aimbot](aimbot.md) | `aimbot.cpp` | Turning a shot into a hit on the server and in the client's simulation |
| [movement](movement.md) | `movement.cpp` | Pmove: gravity, speed, jumps, ladders, barrier clips |
| [melee](melee.md) | `melee.cpp` | Ghosts' melee and IW4's lunge |
| [game_settings](game_settings.md) | `game_settings.cpp` | Match rules, timers, rounds and map changes |
| [quirks](quirks.md) |  | What misleads: platform differences, wrong labels, engine facts that are easy to miss |

## Keeping the notes

- A note is written in the change that learned the fact, dead ends included: what was tried and why it failed saves
  the next attempt.
- A fact says how it is known when that is not reading the PC code: measured in the running game, taken from the Xbox
  dump, or a guess. A name the dumps do not carry is marked "name made up here".
- A function whose purpose is not known keeps its `sub_` name. One that is understood only in part says which part.
- A subject without a component gets a note of its own, and a new note gets a row above.
- Verify that the paths here resolve and that documented function entry addresses agree with `game.hpp`, as described in [AGENTS.md](../../../../AGENTS.md).

## Reference dumps

`re_reference/` holds text exports of four IDA databases: disassembly, pseudocode, names, strings and types. They are
what to read. Neither they nor the databases are in the repository: the dumps are exported from the databases into
each checkout.

| Dump | What it is | Use it for |
| --- | --- | --- |
| `iw6` (`iw6/ship`) | Newest PC build, image base `0x140000000` | The target. Every address in `game.hpp` comes from here. |
| `iw6_old` (`iw6/ship_old`) | Older PC build | Less inlined; read it when the newest build folded a function into its caller. iw6-mod's addresses are for this build. |
| `iw6_xbox` (`iw6/xbox360_dev`) | Xbox 360 dev build (32-bit big-endian PPC) | Full symbols, types and enums. Start here, then map to PC. |
| `iw4_xbox` (`iw4/xbox360_dev`) | IW4 (MW2) Xbox 360 dev build | Symbols and types of the game codxe targets: what a dvar or feature Ghosts dropped did. |

Both PC dumps already carry many engine names, so look a name up there before matching by hand.

Decompiled stock scripts are not in the repository: the iw6-lui dump (LUI, `*.dec.lua`) and the iw6-scripts-dev dump
(GSC, `maps/`). Where they are available, grep them before reverse engineering script-side behaviour; they answer
"which column", "which localization key" and "what does the stock script do" faster than the binary.
`mp_menus/cacloadoututils.dec.lua` has the column maps of the `mp/*Table.csv` string tables, and
`maps/mp/gametypes/_class.gsc` and `_weapons.gsc` build and precache weapon names.

`python tools/asm_slice.py --help` shows how to print a function, its pseudocode, its callers or its references, and
[re_reference/README.md](../../../../re_reference/README.md) has the file formats, the rules and how a dump is exported.
Never open `ship_asm.txt` or `ship_pseudocode.txt` with a file tool: they are up to 170 MB.

## Workflow

1. Find the function, type or enum by name in the Xbox dump and read the pseudocode there.
2. Find the PC equivalent by name; failing that by string references, then by call structure.
3. Confirm every struct offset, argument and constant against PC code before it goes into `game.hpp`.
4. Leave the dump files alone. A name the dump lacks or has wrong is corrected in the IDA database by whoever has
   it, and the dump exported again; until then `game.hpp` carries the right name and its address.
5. No heuristics: a hook or a patch rests on what the PC code does at that address, not on a pattern that happened
   to work in one match. What cannot be read is measured in the running game
   ([testing.md](../testing.md)) and the note says so.

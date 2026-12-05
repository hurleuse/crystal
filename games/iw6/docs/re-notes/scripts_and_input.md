# Scripts, binds and virtual input

`games/iw6/src/components/command.cpp` runs console lines, binds, `exec` and `vstr` as scripts with their own `wait`;
`games/iw6/src/components/binds.cpp` adds binds to any text, makes the stock bind names commands and runs the button
binds of the Binds menu; `games/iw6/src/components/virtual_input.cpp` presses keys and holds the gamepad's sticks and
triggers.

- **A stock bind is an index, not text.** `g_bindCommands` (`0x1409252E0`) lists 101 names, from `""` and `+attack` to
  `skip`. Each of the 256 `KeyState` entries (`down`, `repeats`, `binding`) of a client's key table holds an index
  into it; `anyKeyDown` is at `0x141B32930` and the entries follow, 3368 bytes per client. `Key_Bind_f`
  (`0x140307930`) keeps only text that `Key_GetBindingForCmd` (`0x140307A70`) finds in the list and drops the rest
  without a word. Gamepad buttons share the table (`BUTTON_A` is `+gostand`), and `unbind` forgets the `tolower` that
  `bind` applies to a letter.
- **The stock bind names were never commands.** `CL_ExecBinding` (`0x140302D40`: client, index, key, force notify)
  switches on indices 1 to 96: it presses `kbutton_t`s through `IN_KeyDown` and `IN_KeyUp` (`0x1403060B0`,
  `0x1403060E0`), which take the key as an argument and ignore key 0, or calls the action (`CG_CycleWeapon`, the pause
  menu). Before that `CL_CheckNotify` (`0x140309000`) sends `n <index>`, which is what `notifyOnPlayerCommand` hears.
  `vote yes`, `vote no`, `togglescores` and `skip` have no case. A release only runs for an odd index below 85.
- **Keyboard binds do nothing while the gamepad scheme is on.** `CL_KeyEvent` runs a key's bind only when
  `CL_IsGamepadEnabled` (`0x1403048A0`) is false, `chatmodepublic` and `chatmodeteam` excepted; `CL_GamepadButtonEvent`
  has no such check. Text binds ignore the scheme. They fire on a first press while connected and with none of the
  console, location selection, UI, chat and LUI key catchers (1, 8, `0x10`, `0x20`, `0x40`) up.
- **`CL_ForwardCommandToServer` (`0x14030B3D0`) is the last stop of an unknown command.** `Cmd_ExecuteSingleCommand`
  calls it after `Dvar_Command` and `SV_GameCommand` decline, and it drops any word that starts with `+` or `-`. The
  command component offers the command to every `Fallbacks` facet entry first. That is how the bind names and `+<key>`
  work without registering hundreds of commands or shadowing a real one: `chatmodepublic` is a command, and its bind
  case queues it.
- **`wait` holds the whole buffer.** `Cmd_Wait_f` (`0x14043D980`) sets the one wait count (`0x14467E318`) that
  `Cbuf_Execute` (`0x14043C3C0`) counts down once per call with text, and everything queued behind it waits too. That
  includes the `cmd lui` that LUI's `NotifyServer` queues for a team or class pick. Scripts therefore never enter the
  engine buffer: each console line, bind press, and `exec` or `vstr` started outside a script is a script of its own,
  stepped after every `Cbuf_Execute`. Inside a script, `exec` and `vstr` put their text in front of the rest of it,
  as `Cbuf_InsertText` did in IW4, and `wait` counts that script's frames. The stock `wait` still serves the
  engine's own text.
- **`exec` reads only two files from disk.** `Cmd_Exec_f` (`0x14043CB30`) reads `config_mp.cfg` and `keys_mp.cfg` (or
  `keys.cfg`) through `FS_ReadFile` and runs only their `unbindall`, `bind ` and `seta ` lines (`0x14043D060`, list
  at `0x14092B658`); any other name comes from the fastfiles (`DB_ReadRawFile`). The command component reads
  `crystal/<name>` first, adding `.cfg` to a name without an extension, and hands what it cannot find to the
  original.
- **A text bind is an index past the list.** The binds component keeps one text per key and gives a key the index
  101 + its key number, so the menus, `bind_swap` and `Key_SetBinding` move and replace it like a stock bind.
  Three places read a name by index and are detoured for that: `CL_ExecBinding`, whose
  `CL_CheckNotify` would send the index to the server; `Key_GetBindingCommand` (`0x1403068F0`), which
  `LUI_CoD_KeyEvent` (`0x14021B4D0`) calls for its `keybind` event whenever a menu is up, and which past the list
  reads `0xD`; and `Key_WriteBindings`. iw6-mod numbers its custom binds from 100, which is `skip`, and leaves the
  menu read unchecked.
- **Hints and the Controls menu ask for keys by command.** `GetKeyBindingLocalizedString` (`0x140512F70`) fills a
  `[{+usereload}]` from `CL_GetKeyBindingInternal` (`0x1403067D0`: client, command, two 128-byte names, gamepad
  only), and the menus find the keys to clear with `Key_GetCommandAssignment` (`0x140307AD0`), then write the table
  with `Key_SetBinding` (`Item_Bind_HandleKey`, `0x140513300`, and `LUI_CoD_KeyEvent`). Both stop at two keys and
  take critical section 12, `CRITSECT_KEY_BINDINGS` (13 on Xbox). The binds component adds the keys whose text bind
  starts with the command asked for, after the stock ones, so `+actionslot 1;wait 3;weapnext` on `DPAD_UP` still
  shows in the slot 1 hint. With the gamepad on, a key name is the glyph character, its key number.
- **Binds are saved in `keys_mp.cfg`, gamepad binds excepted.** `Key_WriteBindings` (`0x140308210`: client, file)
  writes `bind <key> "<name>"` for every key with a stock bind that is not a gamepad key; its 8 KB buffer goes through
  `FS_Printf`, which formats into 4 KB. The binds component replaces it: one `FS_Write` (`0x1405270B0`) of the same
  lines plus every text bind, gamepad keys included. The file is read back at start through the whitelist, where
  `bind ` lines pass.
- **Gamepad binds come from the button layout.** `GamerProfile_ExecControllerBindings` (`0x140316AF0`) runs
  `exec` on the profile's `buttons_*` and sticks configs and `buttons_menu_mp`, or on `buttons_unbind` without the
  gamepad, every time the profile loads or the layout changes. `default_mp.cfg` binds `devgui`, `screenshotJPEG` and
  `toggleconsole`, which the stock `Key_Bind_f` drops. While `Cmd_Exec_f` runs a fastfile config, but not the
  whitelisted lines of `config_mp.cfg` and `keys_mp.cfg`, `bind` therefore only sets stock names and leaves a key
  with a text bind alone: a text bind on a gamepad button survives the layout and the dev binds stay dropped.
- **The buffer survives a disconnect.** `Com_ErrorCleanup` (`0x140457A00`) always calls `Cmd_ComErrorCleanup`
  (`0x14043CA60`), which resets the argument nesting, but calls `Cbuf_Init` (`0x14043C6D0`) only for `ERR_DROP`.
  `disconnect` unwinds through it as `ERR_DISCONNECT`, so a script that disconnects carries on, while a drop error
  throws every script away.
- **The gamepad state is 88 bytes per port at `s_gamePads` (`0x147A09D00`).** The XInput button mask is at offset 2
  with the previous one at 4, the trigger values at 8 and 12, the stick axes (left x and y, right x and y, up positive)
  at 24, the previous values after each, rumble at 72 and 76 and the pad type at 80. `GPad_UpdateAll` (`0x1405444D0`)
  refills it from XInput or libScePad at the start of `IN_GamepadsMove`, which then reads the axes
  (`CL_GamepadEvent`) and turns changes into `CL_GamepadButtonEventForPort` presses through the 16 button and key
  pairs at `0x140B5B210`; a trigger above 0 counts as pressed. A value written after `GPad_UpdateAll` reaches every
  reader, which is how the `gpad_*` commands hold sticks and triggers. It only applies while a pad is connected and
  the window has focus.
- **A button bind is an action a component declares.** A component's `Binds` facet
  (`games/iw6/src/components/binds.hpp`) lists them as `Commands` lists commands. Each is a row of the Binds menu, a key
  of `Settings::binds` naming a D-pad direction or bumper, and a `+<name>` command offered through the binds component's
  `Fallbacks`. The button fires its binds under the same conditions as a text bind, and a bind marked `binds::crouched`
  only while the player crouches, so the button keeps its stock use standing. A press that fires a bind is withheld from
  the game with its release: crouch and RB saves the location without throwing a grenade. The command skips the crouch
  check.
- **Held gamepad buttons repeat inside `CL_GamepadRepeatScrollingButtons` (`0x1403022C0`).** It walks the keys
  `Key_IsDown` reports, the engine's own state, and runs a repeat bind only while the UI or LUI catcher is up, without
  going through `CL_GamepadButtonEvent`. A press the engine never saw does not repeat.
- **The stance is three `pm_flags` bits.** Bit 0 is prone, bit 1 ducked and `0x100000` sliding.
  `LUI_LuaCall_Game_GetPlayerStance` (`0x140220CA0`) reads them from `cg.predictedPlayerState` in that order of
  precedence, slide first; `player::crouched` does the same.

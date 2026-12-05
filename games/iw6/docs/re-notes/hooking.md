# Hooking

- **Hooks install at `post_unpack`.** The executable is not loaded yet at `post_start`, so anything that patches
  code waits for `post_unpack` too.
- **`next` reaches the original through `unsafe_call`.** SafetyHook's `call` holds the hook's mutex while the original
  runs. `DB_FindXAssetHeader` can block waiting for the database thread, which calls the same function, so `call`
  deadlocks.
- **A `Hooks` entry hooks what its `game::` symbol declares.** A `Symbol` is a function and gets an inline detour. A
  `Call` is one `call rel32` and its callee, so the entry runs for that caller alone and takes the callee's arguments;
  `next` calls the callee, through the callee's own hook if it has one. A `Mid` is an address and where its operands
  are, a register (`&Registers::rcx`) or memory at a register plus an offset (`memory::Operand{&Registers::rbp,
  -0x30}`); the entry takes a reference to each, which writes straight through. An array of either hooks every site with
  the same entry. A hook that should act for one caller is a `Call`, never a check of the return address.
- **A `Call` checks its site.** Install panics unless the instruction is `E8` with the declared callee as its target,
  so a wrong address or a site another hook took fails at start. The call is pointed at a stub within 2 GB that
  jumps to the entry; the stub never calls, so it is never on the stack.
- **Prefer an inline or call hook over a mid hook when the callback calls game code.** `Com_Error` unwinds the stack,
  and a mid-hook stub has no unwind information. An inline detour or a call stub leaves no such frame.
- **Never call `Com_Error` from inside a `catch` block.** It does not return, so the handler never finishes. Leave
  the handler first and keep the message in static storage; see `compile` in `games/iw6/src/components/gsc.cpp`.
- **Draw from `RB_SwapBuffers`.** Every present goes through it, on the render thread or, while loading, the main
  thread. Take the device lock around any use of the immediate context; see `games/iw6/src/components/gui.cpp`.
- **Per-frame work is a component stage, scheduled work goes through a task queue.** A component's static
  `main_frame` or `server_frame` function runs every frame, as `draw` does. `once` and `loop` of a `scheduler::Queue`
  (`libs/core/include/core/scheduler.hpp`) run a task after a delay or at a fixed period, posted from any thread, and
  a `scheduler::Scope` cancels everything posted under it. The queues are in `games/iw6/src/tasks.hpp`, and
  `games/iw6/src/components/scheduler.cpp` drives both them and the stages. `tasks::main` runs before
  `Com_Frame_Try_Block_Function` (`0x140458230`): `Com_Frame` is virtualised and that function is one jump into the
  protected section, but it is called directly once per frame and takes a detour. `tasks::server` runs before
  `SV_ScrUpdateAgents` (`0x1404871E0`), which `G_RunFrame` calls once, after it has set the `bgs_t` pointer and
  before the first `Scr_RunCurrentThreads`, so entity and script calls are legal there; a level's first frame runs
  on the main thread, the rest on the server thread. Its delays count level time (`level.frametime`), so they
  follow the timescale and stop with the server; the other queues count real time. `tasks::background` runs on a
  thread of its own that sleeps until the next job is due or one is posted.
- **Read and withhold input at `CL_KeyEvent`, `CL_GamepadButtonEvent`, `CL_CharEvent` and `CL_MouseEvent`.**
  `MainWndProc` only queues events (`Sys_QueEvent`) and `Com_EventLoop` hands them to those functions, mouse buttons
  (keys 200 to 204) and the wheel (205 down, 206 up) included. Withhold a release only when its press was withheld, or a
  key held before the capture stays down and the game sees releases it has no press for. The gui component feeds ImGui
  from the same four hooks, so it needs no window procedure hook; the key numbers are translated by the table in
  `games/iw6/src/components/gui.cpp`.
- **Other components hear keys through their `Keys` facet.** The gui component owns the key hooks and calls the
  listeners for every press it lets through and every release, before the game sees them. A listener that returns true
  takes the press, and the game sees neither it nor its release. The gamepad hook only handles gamepad keys, because
  `CL_GamepadButtonEvent` forwards the rest to `CL_KeyEvent`.
- **Gamepad buttons never reach `CL_KeyEvent`.** `CL_GamepadButtonEvent` (`0x140301B70`: client, controller, key,
  down, time) handles keys 1 to 6, 14 to 23 and 28 to 31 itself and forwards every other key to `CL_KeyEvent`. It
  is fed by `CL_GamepadButtonEventForPort` (`0x140301FC0`), by `CL_GamepadGenerateAPad` (`0x140302140`), which
  turns the left stick into the `APAD` keys 28 to 31, and by `Key_ClearStates`. The engine reads XInput and, for
  PlayStation pads, HID, so hooking XInput alone would miss pads.
- **Key numbers are the same on PC and Xbox.** The name table `Key_StringToKeynum` walks (`0x140924410`, 16-byte
  entries of name and number) matches `keyNum_t`. Printable keys are their lower-case ASCII code.
- **`CL_MouseEvent` returning 0 frees the cursor.** The mouse poll only recentres the cursor when it returns 1, so
  skipping it stops mouse look and lets the hidden system cursor move.
- **Never wait on another thread inside `MainWndProc`, and hold no lock across a call that can send the window a
  message.** `ReleaseCapture` re-enters the window procedure with `WM_CAPTURECHANGED` before it returns, so a lock
  taken in a window procedure hook is taken twice.
- **Small functions leave little room.** `Scr_LoadGameType` and `Scr_StartupGameType` are under 40 bytes; check what
  the first five bytes cover before detouring something that size.

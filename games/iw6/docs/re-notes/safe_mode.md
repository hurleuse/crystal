# Safe mode

`games/iw6/src/components/safe_mode.cpp` stops the "Run In Safe Mode?" question the game asks after a run that did not
quit cleanly.

- **`Sys_CheckCrashOrRerun` (`0x140547AC0`) asks it at startup, called from the protected section.** It reads a process
  id from a hidden file in the working directory (`sys_processSemaphoreFile`, `0x147A12AD0`), which every start writes
  and `Sys_NormalExit` (`0x140548D20`) deletes on a clean quit. The file is named `__` and the stem of
  `GetModuleFileName(nullptr)`: `__crystal` under the host, `__iw6mp64_ship` for the stock game. If that process has a
  module with the same file name as this executable, the new one quits. Any other id means the last run died: the check
  writes its own id and asks `WIN_IMPROPER_QUIT_TITLE` with Yes, No and Cancel. Yes calls `Com_ForceSafeMode`
  (`0x1404581D0`), Cancel quits and No carries on.
- **The check runs before `post_unpack`,** so a patch in `post_unpack` comes too late. Patching the question out from
  an earlier hook crashed the game inside the protected section, so the component leaves game code alone. At
  `post_start` it deletes a marker whose process is gone, which is the No answer: the engine finds no marker, writes
  its own id and starts. A marker naming a running copy of the game stays, so the one-instance check still works.
  The mod reads the marker as one little-endian Windows process ID and leaves a short marker to the stock check.

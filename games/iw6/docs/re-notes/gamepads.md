# Gamepads

The PC build ships Sony's libScePad next to XInput and reads DualShock 4 and DualSense pads itself. With a wired
DualSense (checked 2026-11-26) menus, movement, triggers and the mod menu chord all work, with PlayStation glyphs;
nothing in the mod is needed for one.

- **`GPad_Check` (`0x140543FB0`) picks the pad.** XInput port 0 wins; otherwise `scePadReadState` on the handle
  `GPad_Init` opened (`scePadOpen(1, 0, 0, 0)`) decides, and `scePadGetControllerType` returning 2 makes it a
  DualSense. The type is the dword at offset `0x50` of each 88-byte `s_gamePads` entry (`0x147A09D50` for port 0):
  1 XInput, 2 DualShock 4, 3 DualSense. The scePad handle follows it.
- **libScePad finds pads by product id on its own thread.** `scePad_EnumerateDevicesThread` (`0x1406D5EE0`) walks
  the HID interfaces every 500 ms and accepts Sony's vendor `0x054C` with `0x05C4` or `0x09CC` (DualShock 4),
  `0x0BA0` (its wireless adaptor) or `0x0CE6` (DualSense). Each pad gets a reader thread that parses its input
  reports, and `scePadReadState` copies the latest state out as a `ScePadData`.
- **The DualSense Edge (`0x0DF2`) is not in `scePad_IsDualSense`**, so it is never opened.
- **DualSense Bluetooth reports are read one byte late.** `scePad_ParseDualSenseReport` (`0x1406D71A0`) indexes the
  report at `buffer + 2 * bluetooth`, copied from the DualShock 4 parser, but a DualSense Bluetooth report `0x31`
  has one byte (a sequence tag) between the report id and the data, not two. Not observed: the test machine has no
  Bluetooth adapter.
- **Gamepad input only runs while the window has focus.** `IN_Frame` (`0x140544C50`) calls `IN_GamepadsMove`
  only when the game window is the foreground window.
- **`ui_autodetectGamepad` asks at startup.** With a pad attached and the keyboard scheme active, the frontend
  offers to switch to the gamepad scheme. Yes runs `profile_toggleEnableGamepad 1` and No
  `profile_toggleEnableGamepad 0`: the `gpadEnabled` profile setting behind Options, Controls, Gamepad. A
  PlayStation pad swaps the fonts for their `_playstation` variants (`UI_GetPlatformFont`), and LUI reads
  `IsGamepadPS4` and `IsGamepadPS5`.
- **A pad can be tested without pressing it.** Detour `scePad_ParseDualSenseReport` and rewrite bytes of the real
  USB report before it parses: 1 to 4 are the sticks, 5 and 6 the triggers, 8 the hat (low nibble, 8 released,
  0 up, 4 down) with square `0x10`, cross `0x20`, circle `0x40` and triangle `0x80`, 9 has L1 `1`, R1 `2`,
  L2 `4`, R2 `8`, create `0x10`, options `0x20`, L3 `0x40` and R3 `0x80`, 10 PS `1` and the touchpad `2`.
  The keys arrive at `CL_GamepadButtonEventForPort` like real presses.
- **Aim assist is off, but lunges still find targets.** `AimAssist_UpdateScreenTargets` (`0x140178780`) rebuilds a list
  of up to 64 screen targets every frame through one call to `AimAssist_AddToTargetList` (`0x140176F60`, called at
  `0x140178C84`). Slowdown, lock-on and the melee target all pick from that list with `AimAssist_GetBestTarget`, so
  `games/iw6/src/components/melee.cpp` sends that call to a list of its own that only the lunge reads, and the real list
  stays empty (see [Melee](melee.md)).

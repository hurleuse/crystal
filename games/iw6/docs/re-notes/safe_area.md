# Safe area

`games/iw6/src/components/safe_area.cpp` makes the `self.safe_area` setting the only source of the safe area, and the
built-in script `custom_scripts/safe_area.lua` makes LUI read it.

- **Four dvars, two rectangles.** `ScrPlace_Init` (`0x14033D0F0`) registers `safeArea_horizontal` and
  `safeArea_vertical` (`0x141F734A0`, `0x141F734A8`), from which `ScrPlace_CalcSpecificSafeAreaOffsets`
  (`0x14033CD70`, once labelled `SV_UpdateMatchData`) computes the viewable rectangle, and `safeArea_adjusted_*`
  (`0x141F734B0`, `0x141F734B8`) for the adjustable one. Xbox registers all four at 0.9; PC registers the first pair
  at 0.9 and the adjusted pair at 1.0, `read_only`.
- **The profile owns the adjusted pair.** `GamerProfile_UpdateSystemDvars` (`0x140319390`) runs every frame from
  `Com_Frame` and copies the profile's adjusted safe area (`gamerSettings`, `0x141F61120`, 3884 bytes per
  controller, offsets 24 and 28) into the dvars whenever they differ, so a `set` lasts one frame. PC profiles hold
  1.0 and the PC options have no safe area menu. The component jumps over that copy (`0x1403193F8` to
  `0x14031943E`; volume and black level stay) and writes all four dvars from the setting in its `main_frame` stage.
- **LUI asks the engine only for the adjusted pair.** The HUD root (`LUI.mp_hud.hud`) is inset by
  `GameX.GetAdjustedSafeZoneSize()` and follows the dvars on `hud_refresh`. `GameX.GetSafeZoneSize()` without
  arguments, used by the scoreboard, options, class select, round end and pause menus, falls back to
  `SliderBounds.HorzMargin.Min` and `VertMargin.Min`, the 0.9 minimum of the console slider. The script makes it
  fall back to `safeArea_horizontal` and `safeArea_vertical`. The scoreboard's scale check still multiplies by that
  constant in a file-local function.
- **Full-screen HUD layers cancel the inset only on console.** `hud.lua` adds the corners, overlay, game message,
  hints, killcam, low health, points popup, screen effects, match start, damage feedback, icon and fire team layers
  under the inset root, and only its `Engine.IsConsoleGame()` branch sizes them back to the screen. On PC they fill
  the inset rectangle. The script wraps the `hud` type in `LUI.MenuBuilder.m_types` and gives those layers
  offsets that cancel the root's inset.
- **LUI works in a 720-unit-high space.** A root is 720 units high and 720 × aspect ratio wide (`UIRootFull` is
  `0, 0, 1280, 720` at 16:9), not pixels, so 1280 and 720 literals in stock scripts are wrong at other aspect ratios.
- **Scripts that `LUI_CoD_Init` runs see the modules but no in-game root.** `UIRoot0` does not exist yet and
  `getCurrentGlobalRect` returns nothing until an element has been laid out, so such a script replaces functions and
  `MenuBuilder` types rather than touching elements. `GameX` is only loaded outside the frontend, and
  `LUI.mp_hud.hud` only in a game VM that is not Extinction. Errors inside event handlers are as silent as the rest.
- **Files under `games/iw6/embedded/custom_scripts` ship inside the executable.** CMake generates their list from the
  directory, keyed by their path in `crystal/`, and `files::read`, `files::exists` and `assets::custom_scripts` treat
  them as files of that folder that a file on disk replaces. An embedded `custom_scripts/<name>.lua` or `.gsc` runs
  like one on disk, and GSC `#include` finds embedded files too.

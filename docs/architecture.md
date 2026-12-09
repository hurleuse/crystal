# Architecture

One repository for every game mod. Code that is not about one game is a library under `libs/`; each game has a folder
under `games/` and is built into its own `crystal.exe`.

## Layout

| Path | Target | What it holds |
|---|---|---|
| `libs/core/` | `crystal::core` | Text, ranges and reflection helpers, the log, panics and `checked`, the data folder and embedded files, settings kept in a file, task queues |
| `libs/memory/` | `crystal::memory` | Addresses and symbols, patches, and hooks on functions, call sites and instructions (safetyhook) |
| `libs/component/` | `crystal::component` | The registry of a mod's components: the facets and stages its plan names |
| `libs/loader/` | `crystal::loader` | Running a game's executable inside the mod's process, and `crystal_mod`, which builds a mod and its tests |
| `libs/gui/` | `crystal::gui` | Menu, console, canvas, theme, input and effects on Dear ImGui, with no graphics API |
| `libs/gui/backends/d3d11/` | `crystal::gui_d3d11` | `gui::Backend` on Direct3D 11 |
| `libs/gui/backends/null/` | `crystal::gui_null` | A backend that draws nothing and records what it was asked for, for tests |
| `libs/gui/host/` | `crystal::gui_host`, `gui_host` | The harness: a window, a surface for each graphics API, and a scene of everything the library draws |
| `libs/testing/` | `crystal::testing` | The test runner |
| `games/iw6/` | `iw6` | The Call of Duty: Ghosts mod |
| `third_party/` | | Pinned library submodules and the GUI's fonts |
| `re_reference/` | | The disassembly dump of each game, kept out of the repository, read with `tools/asm_slice.py` and written by `tools/ida_export.py` (`re_reference/README.md`) |

Every library needs `core` and none needs another: `memory`, `component`, `loader` and `gui` know nothing of each
other, and a backend needs `gui`. A game links the libraries and backends it uses and joins them in its own code, and
no library includes anything from `games/`.

All of it is for 64-bit Windows: `memory` writes x64 code, and the loader hosts a 64-bit executable that loads at a
fixed base and whose thread-local data fits the slot the loader keeps for it (`libs/loader/src/loader.cpp`).

Each target has a precompiled prelude (`libs/core/include/core/prelude.hpp` and the ones built on it) with what
nearly every file uses: the common headers of the standard library, Windows, all of `core`, and the one header a
library is known by (`memory/hook.hpp`, `component/component.hpp`). A file includes only what is left: the other
headers of the repository it uses, and a header few files need (`<fstream>`, `<zlib-ng.h>`).

A folder is built by convention, with the functions of `cmake/crystal.cmake`: `crystal_library(<name>)` makes
`crystal::<name>` from `include/` and the sources under `src/` (header-only without any), and `crystal_tests(<module>)`
makes the tests from `tests/*.cpp`. `crystal_mod(<game>)` (`libs/loader/mod/mod.cmake`) makes a mod from `src/` and
its tests from `tests/`. Modules under `cmake/dependencies/` use local sources under `third_party/`.
Each dependency is built only when a target needs it. Executables are linked with `ld.lld`, which the configure step asks for.

After cloning or updating the repository, populate the pinned library sources before configuring.
Zycore is a submodule of Zydis.

```sh
git submodule update --init
git -C third_party/zydis submodule update --init
cmake --preset default
cmake --build --preset default
ctest --preset default
```

CMake uses the checked-out libraries and the font files in `third_party/fonts/` offline.

Configuration compiles a C++26 probe for reflection, expansion statements and `std::inplace_vector`.
First-party C++ targets use GCC reflection and allow 67,108,864 operations per constant evaluation. Set
`-DCRYSTAL_CONSTEXPR_OPS_LIMIT=<number>` at configure time to adjust the budget for large reflected tables.

`core/cstring_view.hpp` provides null-terminated text views for the five standard character types, with
P3655R6-style `_csv` literals under `crystal::literals`. A suffix keeps its terminator.
A counted slice returns an ordinary string view. Use `from_terminated` to check a buffer including its final NUL,
and `static_copy` to give text computed at compile time static storage. Sized input preserves embedded NULs.
Use `first_piece().c_str()` to pass the prefix to a C API or `has_nulls()` to reject truncation.
`terminated()` includes the final NUL, while range iteration ends before it.

`core/ranges.hpp` provides `take_prefix` for consuming a bounded span. `core/bytes.hpp` builds endian-aware
`read_word` and `write_word` on it. A transfer that does not fit leaves the span and its storage untouched.

`core/scope.hpp` exposes the Library Fundamentals TS scope guards and resource owner.
`ScopedValue` temporarily replaces variables that can be moved and restored without throwing.
File saves publish complete contents with a same-directory rename. Where Windows supports POSIX rename semantics,
readers with an open handle can finish reading the previous version after a replacement. On other filesystems,
the fallback rename can fail while a reader holds the destination open.

## Adding a game

1. `games/<game>/CMakeLists.txt` calls `crystal_mod(<game> VERSION ... PRELUDE ... EMBED ... LINKS ...)` with the
   backends and libraries the mod needs; `games/iw6/CMakeLists.txt` is the model. The root builds every folder under
   `games/` that has a `CMakeLists.txt` (`-D CRYSTAL_GAMES=iw6` narrows it), and the output is
   `build/bin/<game>/crystal.exe`, with the icon and version resource every mod has.
2. `src/main.cpp` ends in `loader::run(executable, image base, imports, loaded)`, which loads the game's executable,
   binds its imports, with the mod's replacements where there are any, and calls `loaded` right before the game's
   entry point. It panics when the executable loads anywhere else, or does not import a name the mod replaces.
3. `src/plan.hpp` is the mod's plan (`games/iw6/src/plan.hpp`): its stages, the facets its components have with
   the stage each is installed at, and `Component` on `component::Registered`. `component::run(stage)` in the mod's
   own code is what makes a stage happen.
4. `src/game/game.hpp` declares the game's symbols. Follow the address verification rules in [AGENTS.md](../AGENTS.md).
   What is learned about the game is kept beside it, a note per component (`games/iw6/docs/re-notes/README.md` is the model).
5. `tests/` holds the mod's tests, which `crystal_mod` builds as `<game>_tests` with the mod's prelude, embedded
   files and libraries, and a build preset in `CMakePresets.json` builds the mod alone.

## Inside a mod

`games/iw6/src` is the model for where a mod's own code goes. Its layers point one way:
the prelude, then `game/`, then `settings.hpp`, then `components/`.

- The prelude gives every file the libraries, `game/game.hpp`, `plan.hpp` (the plan) and `tasks.hpp` (the queues
  the game's threads serve, which is how code gets onto one of them).
- `game/` is the game: `game.hpp` declares its symbols, `structs/` its types, and a header for each subject gives
  typed access to it (`game/dvar.hpp`, `game/command.hpp`, `game/gsc.hpp`). Where components extend a subject, its
  header holds the registry and the facet that fills it (`facets::Commands` in `game/command.hpp`). Nothing in
  `game/` includes the settings or a component.
- `settings.hpp` is everything the mod keeps in `config.json`, with the types that exist only to be kept there. It
  includes no component.
- `components/` is what the mod does, one `.cpp` for each thing it does: a `Component` whose nested structs are the
  facets it uses (`Hooks`, `Commands`, `Menu`) and whose static functions named after stages run at them. A header
  beside it is what the component offers the others (`games/iw6/src/components/menu.hpp`: the sections of the mod
  menu and its toasts).
- Components are registered in the order they are linked, which is the order of their paths. A place in the game's
  code has one handler (`memory::detour` panics on a second, whatever kind either is), and a stage installs every
  facet before any stage function runs, so that order shows only in the lists components append to and in which
  stage function runs first.
- What a mod does to its game is checked in the game (`games/iw6/docs/testing.md`). Its tests hold what needs no
  running game: the settings file, the embedded scripts, what the headers of `game/` work out on their own.

## The UI library

Everything a mod draws goes through `gui::Canvas`, `gui::menu` and `gui::Console`, which produce ImGui draw lists.
A backend turns those into draw calls. A mod owns a `gui::Context`, of which a process has one, and a backend, and
`context.present(backend, frame, paint)` runs one frame: the input posted since the last one, `paint`, then
`backend.render`. `games/iw6/src/components/gui.cpp` is all of that for one game.

- **Input** (`libs/gui/include/gui/input.hpp`): the game's threads hand over what the player does with `post_key`,
  `post_wheel` and `post_character`, and ask `claimed(key, held)` whether the overlay keeps a key from the game.
  What paints claims its keys with `take(binding)`, or everything with `take_everything()`.
- **The menu** (`libs/gui/include/gui/menu/`): a `menu::Menu` is made with the function that builds its root page
  and holds where the user is in it. A page is rows (`rows.hpp`), each a label and a control over a `Bound` value.
  `settings.hpp` makes the rows of live settings (`config::Live`) from their fields: `menu::rows<Part>(live)`.
  The menu's own style and keys are such parts (`menu::Style`, `menu::Controls`) that a mod puts in its settings.
- **The console** (`libs/gui/include/gui/console.hpp`): the prompt, its history and completion, and the log. A mod
  gives it the names that complete a word, what to show beside one, and what running a line does.
- **Text** (`libs/gui/include/gui/text.hpp`): a context is made with the mod's `Markup`, which splits a line into
  coloured runs, so the game's own strings are drawn the way the game shows them. Without one, text is drawn as is.

- `gui::Backend` (`libs/gui/include/gui/backend.hpp`) is all the library asks of a backend: `capabilities`,
  `begin_frame`, `render`, `capture` (keep what is drawn so far, for glass to blur) and `apply` (draw one effect).
  What a backend asks of its owner is its own: `gui::d3d11::Backend::target` names the swap chain it renders to.
- Effects are data (`libs/gui/include/gui/effects.hpp`): the canvas fills in a `Shadow` or `Glass` and the backend
  draws it with its own shaders. A backend whose `capabilities().effects` is false gets flat fills for glass and no
  shadows, so the menu works on an API before its effects exist.
- Graphics API headers belong in the backends and the host.

### Adding a backend

1. `libs/gui/backends/<api>/` with `include/gui/<api>/backend.hpp`, `src/` and a `CMakeLists.txt` like
   `libs/gui/backends/d3d11/CMakeLists.txt`, which `libs/gui/CMakeLists.txt` adds. `imgui_backend(<name> <libraries>)`
   (`cmake/dependencies/imgui.cmake`) builds ImGui's own renderer for the API.
2. Implement `gui::Backend`. The fields of each effect struct are its shader's uniforms, in order.
3. Give the harness a surface: a class next to `libs/gui/host/src/d3d11_surface.cpp` and an enumerator in `Api`
   (`libs/gui/host/include/gui/host/surface.hpp`). `gui_host --backend <api>` then shows the menu on it.
4. Test it on that surface the way `libs/gui/backends/d3d11/tests/backend.cpp` does: draw, read the pixels back.

## Tests

Every library and mod has a `tests` folder of its own, including each backend and the GUI harness. The test harness
in `libs/testing` is exempt. A suite is a struct,
each of its static functions is a case, and a case fails by panicking; an
exception that nothing catches is a panic too (`libs/core/src/error.cpp`). A case that is there to show a panic says
which, and passes only by panicking with it:

```cpp
struct Scheduler : testing::Suite<Scheduler> {
    static void a_task_runs_once_when_its_delay_has_passed() {
        testing::expect_equal(runs, 1);
    }

    [[=testing::Panics{"is hooked twice"}]] static void a_second_handler_on_a_function_panics() {
        memory::detour<tested::doubled>(first);
        memory::detour<tested::doubled>(second);
    }
};
```

`crystal_tests(<module> PRELUDE ... LINKS ...)` builds `build/bin/<module>_tests.exe` from the module's `tests/*.cpp`
(`crystal_mod` calls it for a mod) and gives CTest one test for each case, named `<module>.<Suite>.<case>` and labelled
`<module>`. `tools/tests/test_asm_slice.py` tests `tools/asm_slice.py` on a small fixture dump and runs under the `tools` label.

- `ctest --preset default` runs everything, `ctest --preset default -L core` one module, `ctest --preset gui` the UI
  library and its backends.
- `build/bin/<module>_tests.exe` runs every case, each in a process of its own; `--list` names them and
  `Suite.case` runs one in this process, which is the one to debug (`--unguarded Suite.case` for a case that has
  to panic).
- A test executable keeps its files in `build/bin/<module>_tests/`, which is emptied before every case, and its log in
  `build/bin/<module>_tests.log`.
- UI logic is tested on the null backend with posted keys and text (`libs/gui/tests/stage.hpp`, used by
  `libs/gui/tests/menu.cpp` and `libs/gui/tests/console.cpp`); a graphics backend is tested by its pixels on the
  software rasterizer.

## The harness

`build/bin/gui_host.exe` (`cmake --build --preset gui`) shows the menu, with a row of every kind, and the console over
a moving backdrop of shapes and text: enough to judge blur, refraction, shadows, fonts and input without a game.

```
gui_host [--backend d3d11] [--warp] [--hidden] [--size 1920x1080]
         [--frames N [--keys Insert,DownArrow,Enter] [--screenshot file.bmp]]
```

- Alone, it opens a window that stays until closed. The menu's own settings (style, keys) and the backdrop's are
  rows of the menu and are saved in `build/bin/gui_host/config.json`.
- `--frames N` scripts the run: the settings are the defaults, every frame lasts 1/60 s, the keys of `--keys` (ImGui
  key names) are pressed one after another, four frames apart from the fourth frame on, a letter or digit typing
  itself as well (`GraveAccent,G,L` opens the console and types `gl`), and the last frame is saved as
  `--screenshot`. With `--warp` (the software rasterizer) two such runs give the same file byte for byte, so
  screenshots can be compared; `--hidden` keeps the window off the screen.
- The scene is `libs/gui/host/src/scene.cpp`: add rows or backdrop there when a new control or effect needs showing.
  Its settings are `host::Settings` (`libs/gui/host/include/gui/host/scene.hpp`).

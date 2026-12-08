# Agent instructions

- Shared libraries are under `libs/` and one mod per game under `games/`; every mod is built as `crystal.exe`. Build with `cmake --preset default`, then `cmake --build --preset default` (or `--preset iw6` for one mod); the output is `build/bin/<game>/crystal.exe`. The build ends with `tools/lint.py`, which holds the house rules as checks: `python tools/lint.py --rules` prints them with examples. `ctest --preset default` runs the tests; each library and mod keeps its own in a `tests` folder ([docs/architecture.md](docs/architecture.md)).

- Hot and per-frame paths (rendering, input, frame/server ticks, and frequently fired hooks) do not allocate on the heap: use `std::array`, `std::inplace_vector`, non-owning views (`std::span`, `std::string_view`, `cstring_view`), `constexpr` tables, or reused buffers instead of building fresh `std::vector`, `std::string`, or `std::format` allocations every frame. Prefer flat, fixed-capacity, or directly indexed storage over node-based containers: avoid `std::unordered_*`, `std::list`, `std::forward_list`, and multi-containers outright, and use `std::map` or `std::set` only when ordered keys or dynamic config serialization require one.

- Do not add fine-grained or speculative mutexes. Keep state owned by a single thread whenever possible and cross threads through `scheduler::Queue` (such as a mod's `tasks.hpp` queues), `Mailbox`, `config::Live` snapshots, or `std::atomic`; when mutable state is genuinely shared across threads, keep it coarse-grained in `Guarded<T>` rather than scattering locks per field or helper.

- Validate external inputs, game pointers, and OS or I/O results once at the boundary (`checked` / `panic` for violated invariants, `std::optional` where absence is a real state). Encode validated invariants in the types passed inward — references, `std::span`, `std::string_view`, or `cstring_view` instead of nullable pointers — and do not repeat `nullptr` or defensive error checks on already-validated data.

- Before a change of more than a few lines is committed, a fresh subagent that has seen only the diff and these rules looks for what is wrong with it, and what it finds is settled first.

- Throwaway probes and test scripts stay out of any commit and out of the game folder.

- The game's code is read in `re_reference/<game>/<build>`, only through `python tools/asm_slice.py` and the rules in [re_reference/README.md](re_reference/README.md) (`--help` has an example of every mode; the listings are too large to open, and the dumps are in no commit: git ignores them): `iw6` (`iw6/ship`) is the build the mod runs, `iw6_xbox` (`iw6/xbox360_dev`) the one with every name and type. What has been learned is in [games/iw6/docs/re-notes](games/iw6/docs/re-notes/README.md), a note per component: read the one for the subject before working on it, and write what the change learned into it, dead ends included. A name or a purpose that is a guess is labelled as one, and nothing is built on a heuristic.

- A change to the UI library is looked at in `build/bin/gui_host.exe` before the game: it shows the menu over a test backdrop, and `--warp --hidden --frames N --keys ... --screenshot file.bmp` scripts it.

- A change that touches in-game behaviour is checked in the running game, and in `crystal.log`, before it is reported as working. Launching the game for that is allowed; [games/iw6/docs/testing.md](games/iw6/docs/testing.md) has the recipes. Never join a public match: never press Enter on FIND GAME.

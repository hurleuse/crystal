# Agent instructions

- Shared libraries are under `libs/`, with one mod per game under `games/`. Build with `cmake --preset default`, then `cmake --build --preset default` (or `--preset iw6` for one mod). The output is `build/bin/<game>/crystal.exe`. `ctest --preset default` runs the tests. Each library and mod keeps its own C++ tests in a `tests` folder, including GUI backends and the host. The test harness in `libs/testing` is exempt from the per-library test requirement. See [docs/architecture.md](docs/architecture.md).

- Hot and per-frame paths (rendering, input, frame/server ticks, and frequently fired hooks) do not allocate on the heap: use `std::array`, `std::inplace_vector`, non-owning views (`std::span`, `std::string_view`, `cstring_view`), `constexpr` tables, or reused buffers instead of building fresh `std::vector`, `std::string`, or `std::format` allocations every frame. Prefer flat, fixed-capacity, or directly indexed storage over node-based containers: avoid `std::unordered_*`, `std::list`, `std::forward_list`, and multi-containers outright, and use `std::map` or `std::set` only when ordered keys or dynamic config serialization require one.

- Implement synchronization primitives in `libs/core`. Do not add fine-grained or speculative mutexes. Keep state owned by a single thread whenever possible and cross threads through `scheduler::Queue` (such as a mod's `tasks.hpp` queues), `Mailbox`, `config::Live` snapshots, or `std::atomic`. When mutable state is genuinely shared across threads, keep it coarse-grained in `Guarded<T>`.

- Validate external inputs, game pointers, and OS or I/O results once at the boundary (`checked` / `panic` for violated invariants, `std::optional` where absence is a real state). Encode validated invariants in the types passed inward — references, `std::span`, `std::string_view`, or `cstring_view` instead of nullable pointers — and do not repeat `nullptr` or defensive error checks on already-validated data.

- Before a change of more than a few lines is committed, a fresh subagent that has seen only the diff and these rules looks for what is wrong with it, and what it finds is settled first.

- Throwaway probes and test scripts stay out of any commit and out of the game folder.

- The game's code is read in `re_reference/<game>/<build>`, only through `python tools/asm_slice.py` and the rules in [re_reference/README.md](re_reference/README.md) (`--help` has an example of every mode; the listings are too large to open, and the dumps are in no commit: git ignores them): `iw6` (`iw6/ship`) is the build the mod runs, `iw6_xbox` (`iw6/xbox360_dev`) the one with every name and type. What has been learned is in [games/iw6/docs/re-notes](games/iw6/docs/re-notes/README.md), a note per component: read the one for the subject before working on it, and write what the change learned into it, dead ends included. A name or a purpose that is a guess is labelled as one, and nothing is built on a heuristic.

- A change to the UI library is looked at in `build/bin/gui_host.exe` before the game: it shows the menu over a test backdrop, and `--warp --hidden --frames N --keys ... --screenshot file.bmp` scripts it.

- A change that touches in-game behaviour is checked in the running game, and in `crystal.log`, before it is reported as working. Launching the game for that is allowed; [games/iw6/docs/testing.md](games/iw6/docs/testing.md) has the recipes. Never join a public match: never press Enter on FIND GAME.

## C++ style

- Indent four spaces per level. Use spaces throughout and remove trailing whitespace. Separate logical groups with one blank line.
- Put a blank line before `return` or `co_return` unless it is the first statement of a block or follows a label.
- Keep opening braces on the line of the construct they open. Standalone scope blocks and nested initializer elements can open with a brace on its own line.
- Put an explicitly constructed type on the left, as in `ImVec2 pen{1.0f, 2.0f};`. Use `auto` when the expression supplies the type, as in `const auto total = first + second;`.
- Lead function declarations and definitions with the return type. Use trailing return types for lambdas or when the return type depends on parameter names.
- Use one designator per line and a trailing comma when an initializer has multiple designators. If a parameter, argument, or initializer list needs wrapping, break after the opening delimiter, put one element per line, and put the closing delimiter on its own line.
- Use `PascalCase` for types, concepts, and template parameters. Use `snake_case` for functions, variables, namespaces, and enumerators. Keep the original API spelling for functions in `Imports`.
- Use `using` for aliases, concepts or `requires` for constraints, `nullptr` for null pointers, lambdas for binding, and `std::ranges` algorithms for whole ranges. Use constants, functions, or reflection in place of macros.
- Add comments only for an external constraint, a deliberate deviation, or a reference that saves research. Keep banners, docstrings, TODO markers, and edit narration out of the code.
- When a file needs an exception to a C++ rule, document the rule and the reason in a file-level `// allow <rule>: <reason>` comment. For example, `// allow crash-only: the script compiler reports a bad script by throwing`.

## C++ implementation

- Use `panic` or `checked` for unexpected conditions. Avoid `try` and `catch` for recovery. Let the panic stack trace identify callers and keep `std::source_location` out of call chains.
- Use `one_of(value, candidates...)` to compare one value against several candidates and `any_set` to test flags.
- `settings<Parts...>()` and `view<Parts...>()` own their snapshots. Bind the whole snapshot with `const auto& [part] = settings<Part>();` or use `*` and `->` within a single full-expression. A reference or pointer into a temporary snapshot dangles after that expression.
- When the same group of three or more consecutive member assignments appears in multiple places, put it in a function shared by the callers.
- The GUI library uses `gui::Backend` to reach graphics APIs. Direct3D, DXGI, and `imgui_impl` headers belong under `libs/gui/backends/` or `libs/gui/host/`.
- Within a mod, keep dependencies pointing from components to settings and game code. `src/settings.hpp` can include game headers, and `src/game/` depends on neither settings nor components.

## Repository and documentation

- Keep `main` as the only local branch and use a single checkout, with one agent or human making changes at a time.
- Do not add data migration code. Read and write the current format.
- Use repository-relative paths or refer to locations by role, such as “the game folder.” Keep user directories, usernames, hostnames, and network addresses out of the repository. The game's own network strings in reference dumps are an exception.
- Verify that every link and repository path named in documentation resolves.
- For each function `Symbol` in a game's `src/game/game.hpp`, verify that its address is a function entry in the game's ship dump. Verify that data symbols point outside code. Check function entry addresses cited in the game's documentation against its `game.hpp`.

# Agent instructions

- Shared libraries are under `libs/` and one mod per game under `games/`; every mod is built as `crystal.exe`. Build with `cmake --preset default`, then `cmake --build --preset default` (or `--preset iw6` for one mod); the output is `build/bin/<game>/crystal.exe`. The build ends with `tools/lint.py`, which holds the house rules as checks: `python tools/lint.py --rules` prints them with examples. `ctest --preset default` runs the tests; each library and mod keeps its own in a `tests` folder ([docs/architecture.md](docs/architecture.md)).

- Before a change of more than a few lines is committed, a fresh subagent that has seen only the diff and these rules looks for what is wrong with it, and what it finds is settled first.

- Every finished change is deployed, committed and pushed, without asking: copy `build/bin/iw6/crystal.exe` next to the game's `iw6mp64_ship.exe` (quit the game first; the file is locked while it runs), commit to `main` and `git push origin main`. Throwaway probes and test scripts stay out of the commit and out of the game folder.

- The game's code is read in `re_reference/<game>/<build>`, only through `python tools/asm_slice.py` and the rules in [re_reference/README.md](re_reference/README.md) (`--help` has an example of every mode; the listings are too large to open, and the dumps are in no commit: git ignores them): `iw6` (`iw6/ship`) is the build the mod runs, `iw6_xbox` (`iw6/xbox360_dev`) the one with every name and type. What has been learned is in [games/iw6/docs/re-notes](games/iw6/docs/re-notes/README.md), a note per component: read the one for the subject before working on it, and write what the change learned into it, dead ends included. A name or a purpose that is a guess is labelled as one, and nothing is built on a heuristic.

- A change to the UI library is looked at in `build/bin/gui_host.exe` before the game: it shows the menu over a test backdrop, and `--warp --hidden --frames N --keys ... --screenshot file.bmp` scripts it.

- A change that touches in-game behaviour is checked in the running game, and in `crystal.log`, before it is reported as working. Launching the game for that is allowed; [games/iw6/docs/testing.md](games/iw6/docs/testing.md) has the recipes. Never join a public match: never press Enter on FIND GAME.

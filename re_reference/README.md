# re_reference

This folder holds IDA text exports of the game executables that crystal is built against. Use them to check a struct
layout, an offset or a game behavior against the asm without opening IDA. Agents are the main users, but
humans can use them too. [games/iw6/docs/re-notes](../games/iw6/docs/re-notes/README.md) says which dump to use for
what.

The dumps are the games' own code and are not in the repository: git ignores everything in this folder but this file.
A checkout gets them by exporting them from its own databases (see Exporting).

| Path | `asm_slice.py` name | Content |
|---|---|---|
| `iw6/ship/` | `iw6` | IW6 (Ghosts) MP PC, the build the mod runs. Image base `0x140000000`. Every address in `game.hpp` comes from here |
| `iw6/ship_old/` | `iw6_old` | IW6 MP PC, an older build that also reports 1.1.4. Image base `0x140000000`. iw6-mod's addresses are for this build |
| `iw6/xbox360_dev/` | `iw6_xbox` | IW6 MP Xbox 360 dev build, 32-bit big-endian PPC, with every name and type |
| `iw4/xbox360_dev/` | `iw4_xbox` | IW4 (MW2) MP Xbox 360 dev build, with every name and type |

## Files

| File | Content |
|---|---|
| `ship_asm.txt.xz` | The packed disassembly, code and data in address order, in parts `.xz.000`, `.xz.001` and so on when it is large. `asm_slice.py` unpacks it |
| `ship_asm.txt` | The full disassembly with IDA names, unpacked from `ship_asm.txt.xz`. Never open it with a file tool |
| `ship_pseudocode.txt.xz` | The Hex-Rays output of every function that decompiles, unpacked the same way to `ship_pseudocode.txt` |
| `func_index.txt` | The line in `ship_asm.txt`, the start, the end and the name of each function chunk (`FUNC`, or `TAIL` for a piece that lies elsewhere) |
| `funcs.txt` | The start, end, size, xref count and name of each function |
| `names.txt` | Each named address and its kind: `func`, `code` or `data` |
| `strings.txt` | Each string with its address, length, IDA string type and xref count, C escapes in the text |
| `types.h` | The local types of the IDA database. Struct and union members carry their offset, the head line the size |
| `imports.txt`, `exports.txt`, `segments.txt`, `ptr_tables.txt` | Imports, exports, segments with IDA's type and permission bits, and runs of three or more pointers to function starts outside the code (in a PC dump, outside the writable segments too) |

## Rules for agents

- Never open `ship_asm.txt` or `ship_pseudocode.txt` with a file tool, `Get-Content` or `ReadAllLines`. They are 20 MB to 170 MB.
- Print one function with `python tools/asm_slice.py <dump> <name or address>`, its pseudocode with `-p`. `--help` has an example of every mode.
- For a fast text search, use `rg -n -m <count>` on `ship_asm.txt`. Then map all hit addresses to functions with one `asm_slice.py -l` call.
- Write a PC regex in the IDA form: `\+0A2h\]`, not `0xa2`. The Xbox dumps write `0xA2`.
- Find a dvar name or an error text in `strings.txt`, its label in `names.txt`, then the code that uses it with `-x`.
- Use the dump of the build that made the address. A crystal address needs `iw6`, an iw6-mod one `iw6_old`.
- Do not edit the export files. Export the dump again from IDA when the game build or the database changes.
- `asm_slice.py` unpacks `ship_asm.txt.xz` to `ship_asm.txt` on the first use. Before you use `rg`, run `python tools/asm_pack.py unpack`.
- To add a dump, export it to `<game>/<build>/` (see Exporting) and add its name to `DUMPS` in `tools/asm_slice.py`.

## Reading a dump

- **Mangled names are shown demangled.** On Xbox a function is `Dvar_RegisterBool(char const *,bool,uint,char const *)`
  and a global `CmdArgs cmd_args`, so anchor with `"^Dvar_RegisterBool\("` instead of `$`. A name ported to a PC
  database by hand is bare, and so is every name in the pseudocode.
- **A line is the address in lower-case hex, a label if the address has a name, then IDA's text.** Operands keep
  IDA's form: `[rax+74h]` and `0B8h` on PC, `0x74` on Xbox. A `loc_`, `off_` or `dword_` name ends in its address.
- **`; FUNC` starts a function and `; TAIL` a piece of one that lies elsewhere**, both followed by the start, end and
  name. A `;` line without a keyword is the declaration IDA has for what follows. Printing a function prints its
  entry chunk; follow a jump into a tail by its address.
- **A string label is `a` and the start of the text**, `aUsageSNameDefa` for `"USAGE: %s <name> <default>"`.
- **`db` with bare hex pairs is bytes IDA never made into an item.** They are all listed in the read-only segments,
  where the constant tables are; in writable segments only gaps of up to 256 bytes between items, which is the
  integer column of a table of pointers; in executable segments not at all.
- **An item prints at most 1024 rows, and only its first when it is all zero.**
- **The PC databases are memory dumps, so their writable segments are exported without contents.** What a running
  game had in memory belongs to that session: paths, addresses, names. An item there prints as `db <size> dup(?)`
  unless it is a pointer into the image, and its strings are in neither `strings.txt` nor a comment. Read the values
  of such a table in the Xbox dump or in the running game.
- **The pseudocode is one batch run.** Prototypes Hex-Rays guessed, extra arguments to a variadic call among them,
  are not evidence; the asm decides.
- **`-c` finds only direct `call` (PC) and `bl` (Xbox) lines.** A tail jump, a call through a table or a callback
  is found with `-x`, or by the table's address in `ptr_tables.txt`.

## Exporting

`tools/ida_export.py` writes every file of a dump from a database, with IDA 9.5 or later and the decompiler for the
processor:

```
idat -A -S"tools/ida_export.py re_reference/<game>/<build> [memory-dump]" -L<log file> <database>
```

It takes ten to twenty minutes and exits without saving the database. Git Bash rewrites the `-S` argument unless
`MSYS_NO_PATHCONV=1` is set. A packed listing over 90 MB is split into `.xz.000`, `.xz.001` and so on, so that
they fit a host with a file size limit (GitHub rejects files over 100 MB); `python tools/asm_pack.py pack <dump>` packs and splits an unpacked listing the same way.

`memory-dump` is for a database made from the memory of a running process, which both PC ones are. It leaves out
what the session wrote: the contents of writable segments, the strings found there with the labels IDA derived from
them, and repeatable function comments, which scripts fill with the strings a function touches. Search a fresh
export for the paths and names of the machine the dump came from before sharing it.

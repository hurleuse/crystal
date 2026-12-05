"""Checks tools/asm_slice.py against a small dump written here: python tools/tests/test_asm_slice.py."""

import lzma
import pathlib
import subprocess
import sys
import tempfile

TOOL = pathlib.Path(__file__).resolve().parent.parent / "asm_slice.py"
ASM = """; SEGMENT 401000 403000 .text

; FUNC 401000 40100a first
401000 push rbp
401004 call second
401009 retn

; FUNC 401010 401013 second
401010 xor eax, eax
401012 retn
402000 table dq offset first
"""
PSEUDOCODE = """; FUNC 401000 first
void first() { second(); }

; FUNC 401010 second
int second() { return 0; }
"""
NAMES = """; ea kind name
401000 func first
401010 func second
402000 data table
"""
CASES = (
    (("-l", "401004", "402004"), ("401004: first+0x4 (401000..40100a, line 3)", "402004: no function (the name before it is table+0x4)"), ()),
    (("^second$",), ("; second 401010..401013 (ship_asm.txt line 8)", "401010 xor eax, eax", "401012 retn"), ("401009 retn", "402000 table")),
    (("401004", "-a", "-m", "1"), ("401004 call second",), ("401000 push rbp",)),
    (("table",), ("402000 table dq offset first",), ()),
    (("-p", "^first$"), ("void first() { second(); }",), ("int second()",)),
    (("-c", "^second$"), ("; calls of second", "first+0x4: 401004 call second"), ("401010 xor",)),
    (("-x", "table"), ("; references to table",), ("402000 table dq",)),
    (("-x", "^first$"), ("; references to first", "402000: 402000 table dq offset first"), ("401000 push",)),
    (("-r", "retn"), ("first+0x9: 401009 retn", "second+0x2: 401012 retn"), ()),
    (("nothing",), ("nothing: no name matches",), ()),
)


def asm_line(marker):
    return ASM.split("\n").index(marker) + 1


def write_dump(folder):
    folder.mkdir(parents=True)
    index = "".join(f"{asm_line(head)}:{head}\n" for head in ("; FUNC 401000 40100a first", "; FUNC 401010 401013 second"))
    (folder / "func_index.txt").write_text(index, encoding="utf-8", newline="\n")
    (folder / "names.txt").write_text(NAMES, encoding="utf-8", newline="\n")

    for name, text in (("ship_asm.txt", ASM), ("ship_pseudocode.txt", PSEUDOCODE)):
        with lzma.open(folder / f"{name}.xz", "wb") as packed:
            packed.write(text.encode())


def run(root, *arguments):
    return subprocess.run([sys.executable, str(TOOL), "--root", str(root), *arguments], capture_output=True, text=True)


def main():
    failures = []

    with tempfile.TemporaryDirectory() as temporary:
        root = pathlib.Path(temporary)
        write_dump(root / "sample" / "ship")

        for arguments, present, absent in CASES:
            result = run(root, "sample/ship", *arguments)
            wrong = [text for text in present if text not in result.stdout] + [text for text in absent if text in result.stdout]
            if result.returncode or wrong:
                failures.append(f"{' '.join(arguments)}: exit {result.returncode}, wrong about {wrong}\n{result.stdout}{result.stderr}")

        unknown = run(root, "other", "first")
        if unknown.returncode == 0 or "iw6" not in unknown.stderr:
            failures.append(f"a dump that does not exist: exit {unknown.returncode}\n{unknown.stderr}")

    print("\n".join(failures) if failures else f"{len(CASES) + 1} cases hold")

    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())

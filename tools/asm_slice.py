import argparse
import bisect
import itertools
import lzma
import pathlib
import re
import sys
import typing

ROOT = pathlib.Path(__file__).resolve().parent.parent / "re_reference"
DUMPS = {
    "iw6": "iw6/ship",
    "iw6_old": "iw6/ship_old",
    "iw6_xbox": "iw6/xbox360_dev",
    "iw4_xbox": "iw4/xbox360_dev",
}
LISTINGS = ("ship_asm.txt", "ship_pseudocode.txt")
INDEX_LINE = re.compile(r"^(\d+):; (FUNC|TAIL) ([0-9a-f]+) ([0-9a-f]+) (.*)$")
ADDRESS_TARGET = re.compile(r"(?:0x|[A-Za-z]+_)?([0-9A-Fa-f]{6,16})")
LINE_ADDRESS = re.compile(rb"([0-9a-f]+) ")
NAME_CHARACTER = r"[\w$?@]"
FUNCTION_LINES = 400
DATA_LINES = 40
MAX_NAME_MATCHES = 20
EXAMPLES = r"""examples:
  asm_slice.py iw6 "^Dvar_RegisterBool$"          # the asm of a function, by a regex on its name
  asm_slice.py iw6 "^Dvar_RegisterBool$" -p       # its pseudocode
  asm_slice.py iw6 1405362EF -a -m 80             # 80 lines around an address
  asm_slice.py iw6 -l 1405362EF 140536330         # which function each address is in: a call stack
  asm_slice.py iw6 -c "^Dvar_RegisterBool$"       # every direct call of it
  asm_slice.py iw6 -x "^Dvar_RegisterBool$"       # every line that names it: calls, jumps, tables
  asm_slice.py iw6 keynames -m 100                # a data item and the 100 lines from it on
  asm_slice.py iw6 -r "\+2F5Ch\]"                 # every asm line matching a regex, with its function
  asm_slice.py iw6_xbox -p -r "pm_flags & 0x100000"   # the same over the pseudocode

A target of six or more hex digits is an address, with or without 0x or an IDA prefix such as sub_. Anything else is
a regex on the function names in func_index.txt, then on the names in names.txt, and the first 20 matches print.
"""


class Entry(typing.NamedTuple):
    line: int
    kind: str
    start: int
    end: int
    name: str


class Dump:
    def __init__(self, folder):
        self.folder = folder
        self.entries = []
        with open(folder / "func_index.txt", encoding="utf-8", errors="replace") as file:
            for text in file:
                if match := INDEX_LINE.match(text.rstrip("\r\n")):
                    line, kind, start, end, name = match.groups()
                    self.entries.append(Entry(int(line), kind, int(start, 16), int(end, 16), name))
        self.entries.sort(key=lambda entry: entry.start)
        self.starts = [entry.start for entry in self.entries]
        self.next_lines = sorted(entry.line for entry in self.entries)
        self._names = None

    def names(self):
        if self._names is None:
            with open(self.folder / "names.txt", encoding="utf-8", errors="replace") as file:
                rows = (text.rstrip("\r\n").split(" ", 2) for text in file if not text.startswith(";"))
                self._names = sorted((int(ea, 16), kind, name) for ea, kind, name in rows)

        return self._names

    def listing(self, name):
        return open(unpack(self.folder, name), "rb")

    def containing(self, address):
        index = bisect.bisect_right(self.starts, address) - 1
        entry = self.entries[index] if index >= 0 else None

        return entry if entry is not None and address < entry.end else None

    def functions_named(self, pattern):
        regex = re.compile(pattern)

        return [entry for entry in self.entries if entry.kind == "FUNC" and regex.search(entry.name)]

    def data_named(self, pattern):
        regex = re.compile(pattern)

        return [(ea, name) for ea, kind, name in self.names() if kind == "data" and regex.search(name)]

    def line_after(self, line):
        index = bisect.bisect_right(self.next_lines, line)

        return self.next_lines[index] if index < len(self.next_lines) else None

    def describe(self, address):
        entry = self.containing(address)
        if entry is None:
            return f"{address:x}"
        offset = f"+0x{address - entry.start:x}" if address != entry.start else ""

        return f"{entry.name}{offset}"


def packed_parts(folder, name):
    packed = folder / f"{name}.xz"
    if packed.exists():
        return [packed]

    return sorted(folder.glob(f"{name}.xz.[0-9][0-9][0-9]"))


def unpack(folder, name):
    path = folder / name
    stamp_path = folder / f"{name}.stamp"
    parts = packed_parts(folder, name)
    if not parts:
        return path
    stamp = str(sum(part.stat().st_size for part in parts))
    if path.exists() and stamp_path.exists() and stamp_path.read_text() == stamp:
        return path
    print(f"; unpacking {parts[0]}", file=sys.stderr, flush=True)
    temporary = folder / f"{name}.tmp"
    decompressor = lzma.LZMADecompressor()
    with open(temporary, "wb") as target:
        for part in parts:
            with open(part, "rb") as source:
                while chunk := source.read(1 << 20):
                    target.write(decompressor.decompress(chunk))
    if not decompressor.eof:
        temporary.unlink()
        sys.exit(f"{parts[0]}: the packed listing ends early; a part is missing or cut short")
    temporary.replace(path)
    stamp_path.write_text(stamp)

    return path


def line_address(text):
    match = LINE_ADDRESS.match(text)

    return int(match.group(1), 16) if match else None


def lines_from(file, line):
    return itertools.islice(file, line - 1, None)


def show(lines, limit):
    print(b"".join(lines[:limit]).decode(errors="replace").strip("\n"))
    if len(lines) > limit:
        print(f"; ... {len(lines) - limit} more lines, raise --max-lines")
    print()


def chunk_lines(dump, file, entry):
    last = dump.line_after(entry.line)
    lines = lines_from(file, entry.line) if last is None else itertools.islice(file, entry.line - 1, last - 1)

    return list(itertools.takewhile(lambda text: (line_address(text) or 0) < entry.end, lines))


def lines_at(file, address, count):
    lines = itertools.dropwhile(lambda text: text.startswith(b";") or (line_address(text) or 0) < address, file)

    return list(itertools.islice(lines, count))


def around(lines, address, count):
    hit = next((index for index, text in enumerate(lines) if (line_address(text) or 0) >= address), len(lines))
    first = max(0, hit - count // 2)

    return lines[first:first + count]


def resolve(dump, target, with_data):
    if match := ADDRESS_TARGET.fullmatch(target):
        address = int(match.group(1), 16)

        return [(dump.containing(address), address)]

    found = [(entry, entry.start) for entry in dump.functions_named(target)]
    if not found and with_data:
        found = [(None, ea) for ea, _ in dump.data_named(target)]
    if len(found) > MAX_NAME_MATCHES:
        print(f"; {target}: {len(found)} names match, showing {MAX_NAME_MATCHES}")

    return found[:MAX_NAME_MATCHES]


def print_asm(dump, args, entry, address):
    with dump.listing("ship_asm.txt") as file:
        if entry is None:
            show(lines_at(file, address, args.max_lines or DATA_LINES), args.max_lines or DATA_LINES)
        elif args.around:
            print(f"; {entry.name} {entry.start:x}..{entry.end:x} (ship_asm.txt line {entry.line})")
            show(around(chunk_lines(dump, file, entry), address, args.max_lines or DATA_LINES), args.max_lines or DATA_LINES)
        else:
            print(f"; {entry.name} {entry.start:x}..{entry.end:x} (ship_asm.txt line {entry.line})")
            show(chunk_lines(dump, file, entry), args.max_lines or FUNCTION_LINES)


def owner(dump, entry):
    if entry.kind == "FUNC":
        return entry

    return next((other for other in dump.entries if other.kind == "FUNC" and other.name == entry.name), entry)


def print_pseudocode(dump, args, entry, address):
    if entry is None:
        print(f"{address:x}: no function\n")
        return

    head = f"; FUNC {owner(dump, entry).start:x} ".encode()
    with dump.listing("ship_pseudocode.txt") as file:
        lines = itertools.dropwhile(lambda text: not text.startswith(head), file)
        header = next(lines, None)
        if header is None:
            print(f"{entry.name}: no pseudocode\n")
            return
        body = itertools.takewhile(lambda text: not text.startswith(b"; FUNC "), lines)
        show([header, *body], args.max_lines or FUNCTION_LINES)


def print_location(dump, args, entry, address):
    if entry is None:
        before = [(ea, name) for ea, kind, name in dump.names() if ea <= address]
        nearest = f" (the name before it is {before[-1][1]}+0x{address - before[-1][0]:x})" if before else ""
        print(f"{address:x}: no function{nearest}")
        return

    print(f"{address:x}: {dump.describe(address)} ({entry.start:x}..{entry.end:x}, line {entry.line})")


def names_regex(pattern, offset=0):
    if offset:
        return re.compile(f"(?<!{NAME_CHARACTER}){pattern}\\+(?:0x)?0*{offset:X}h?(?![0-9A-Fa-f])".encode(), re.IGNORECASE)

    return re.compile(f"(?<!{NAME_CHARACTER}){pattern}(?!{NAME_CHARACTER})".encode())


def asm_hits(dump, file, regex):
    return ((dump.describe(line_address(text) or 0), text) for text in file if regex.search(text))


def show_hits(hits, limit):
    for where, text in itertools.islice(hits, limit):
        print(f"{where}: {text.decode(errors='replace').strip()}")
    if next(hits, None) is not None:
        print("; more hits, raise --max-lines")
    print()


def item_start(dump, address):
    start = None
    with dump.listing("ship_asm.txt") as file:
        for text in file:
            if (line := line_address(text)) is not None:
                if line > address:
                    break
                start = line

    return start


def reference_target(dump, entry, address):
    if entry is not None:
        name = owner(dump, entry).name

        return name, re.escape(name), 0

    start = item_start(dump, address)
    if start is None:
        return None
    name = next((name for ea, _, name in dump.names() if ea == start), None)
    if name is None:
        return f"the unnamed item at {start:x}", f"[A-Za-z]+_{start:X}", address - start

    return name, re.escape(name), address - start


def print_callers(dump, args, entry, address):
    if entry is None:
        print(f"{address:x}: no function\n")
        return

    name = owner(dump, entry).name
    regex = re.compile(rb"\s(?:call|bl)\s+(?:cs:)?" + re.escape(name.encode()) + f"(?!{NAME_CHARACTER})".encode())
    print(f"; calls of {name}")
    with dump.listing("ship_asm.txt") as file:
        show_hits(asm_hits(dump, file, regex), args.max_lines or FUNCTION_LINES)


def print_xrefs(dump, args, entry, address):
    target = reference_target(dump, entry, address)
    if target is None:
        print(f"{address:x}: nothing in the listing\n")
        return

    name, pattern, offset = target
    regex = names_regex(pattern, offset)
    print(f"; references to {name}{f'+0x{offset:x}' if offset else ''}")
    with dump.listing("ship_asm.txt") as file:
        hits = asm_hits(dump, file, regex)
        start = owner(dump, entry).start if entry is not None else address - offset
        show_hits((hit for hit in hits if not hit[1].startswith(b";") and line_address(hit[1]) != start), args.max_lines or FUNCTION_LINES)


def pseudocode_hits(file, regex):
    function = ""
    for text in file:
        if text.startswith(b"; FUNC "):
            function = text.decode(errors="replace").split(" ", 3)[3].strip()
        elif regex.search(text):
            yield function, text


def print_matches(dump, args, pattern):
    regex = re.compile(pattern.encode())
    with dump.listing("ship_pseudocode.txt" if args.pseudocode else "ship_asm.txt") as file:
        hits = pseudocode_hits(file, regex) if args.pseudocode else asm_hits(dump, file, regex)
        show_hits(hits, args.max_lines or FUNCTION_LINES)


def main():
    parser = argparse.ArgumentParser(
        description="Print functions from a re_reference IDA dump without reading the whole file.",
        epilog=EXAMPLES,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("dump", help=f"one of {', '.join(DUMPS)}, or a folder under --root")
    parser.add_argument("targets", nargs="+", help="hex addresses, or a regex on the names")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("-l", "--list", action="store_true", help="print the containing function of each target only (use for call stacks)")
    mode.add_argument("-c", "--callers", action="store_true", help="list every direct call of the named function")
    mode.add_argument("-x", "--xrefs", action="store_true", help="list every asm line that names the target: calls, jumps, tables")
    mode.add_argument("-r", "--refs", action="store_true", help="the targets are regexes on listing lines; list every match with its function")
    parser.add_argument("-p", "--pseudocode", action="store_true", help="print the pseudocode of the function instead of its asm; with -r, search the pseudocode")
    parser.add_argument("-a", "--around", action="store_true", help="print only --max-lines around the address instead of the whole function")
    parser.add_argument("-m", "--max-lines", type=int, help=f"default {FUNCTION_LINES} for a function or a search, {DATA_LINES} for data and --around")
    parser.add_argument("--root", type=pathlib.Path, default=ROOT, help="the folder the dumps are under (default: re_reference)")
    args = parser.parse_args()

    folder = args.root / DUMPS.get(args.dump, args.dump)
    if not (folder / "func_index.txt").is_file():
        parser.error(f"{args.dump} is not a dump: choose from {', '.join(DUMPS)}")
    if args.pseudocode and (args.list or args.callers or args.xrefs or args.around):
        parser.error("-p goes with a function target or with -r")

    dump = Dump(folder)

    if args.refs:
        for target in args.targets:
            print_matches(dump, args, target)
        return

    action = print_location if args.list else print_callers if args.callers else print_xrefs if args.xrefs else print_pseudocode if args.pseudocode else print_asm
    for target in args.targets:
        resolved = resolve(dump, target, action is not print_pseudocode)
        if not resolved:
            print(f"{target}: no name matches\n")
        for entry, address in resolved:
            action(dump, args, entry, address)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    main()

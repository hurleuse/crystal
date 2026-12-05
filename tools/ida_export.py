import lzma
import math
import pathlib
import re
import sys
import traceback

import ida_auto
import ida_bytes
import ida_funcs
import ida_hexrays
import ida_ida
import ida_lines
import ida_loader
import ida_nalt
import ida_name
import ida_pro
import ida_segment
import ida_typeinf
import idautils
import idc

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from asm_pack import split_packed  # noqa: E402

MAX_ITEM_LINES = 1024
BYTES_PER_ROW = 16
UNEXPLORED_GAP_LIMITS = {"r--": math.inf, "rw-": 256}
MEMORY_DUMP = "memory-dump"
MIN_TABLE_POINTERS = 3

COMMENT_COLORS = ida_lines.SCOLOR_REGCMT + ida_lines.SCOLOR_RPTCMT + ida_lines.SCOLOR_AUTOCMT
COMMENT_START = re.compile(f"(?<! )({re.escape(ida_lines.SCOLOR_ON)}[{re.escape(COMMENT_COLORS)}])")
LINE_PREFIX = re.compile(r"^\S+:([0-9A-F]+)\s*(.*)$")
PERMISSIONS = ((ida_segment.SEGPERM_READ, "r"), (ida_segment.SEGPERM_WRITE, "w"), (ida_segment.SEGPERM_EXEC, "x"))


class Listing:
    def __init__(self, folder, name):
        self.folder = folder
        self.name = name
        self.file = lzma.open(folder / f"{name}.xz", "wb", preset=6)
        self.line = 0

    def write(self, *lines):
        for line in lines:
            self.file.write((line + "\n").encode())
            self.line += 1

    def close(self):
        self.file.close()
        split_packed(self.folder, self.name)



def text_file(path):
    return open(path, "w", encoding="utf-8", newline="\n")


def show_names_only():
    ida_ida.inf_set_demnames((ida_ida.inf_get_demnames() & ~ida_ida.DEMNAM_MASK) | ida_ida.DEMNAM_NAME)
    ida_ida.inf_set_xrefnum(0)
    ida_ida.inf_set_cmtflg(ida_ida.inf_get_cmtflg() & ~ida_ida.SCF_ALLCMT)


def permissions(segment):
    return "".join(letter if idc.get_segm_attr(segment, idc.SEGATTR_PERM) & bit else "-" for bit, letter in PERMISSIONS)


def forget_runtime_contents():
    runtime = {segment for segment in idautils.Segments() if "w" in permissions(segment)}

    for segment in runtime:
        for ea in list(idautils.Heads(segment, idc.get_segm_end(segment))):
            flags = ida_bytes.get_flags(ea)
            if ida_bytes.is_strlit(flags):
                size = ida_bytes.get_item_size(ea)
                ida_bytes.del_items(ea, ida_bytes.DELIT_SIMPLE, size)
                ida_bytes.create_data(ea, ida_bytes.FF_BYTE, size, idc.BADADDR)
                if ida_bytes.has_auto_name(flags):
                    ida_name.set_name(ea, "", ida_name.SN_NOWARN)

    # Scripts fill repeatable function comments with the strings a function touches, runtime ones included.
    for function in idautils.Functions():
        idc.set_func_cmt(function, "", True)

    return runtime


def chunk_end(ea):
    chunk = ida_funcs.fchunk_info_t()
    ida_funcs.get_fchunk_info(chunk, ea)

    return chunk.end_ea


def first_line(ea):
    return ida_lines.tag_remove(COMMENT_START.sub(r" \1", ida_lines.generate_disasm_line(ea, 0)))


def further_lines(ea, size):
    if size == 1 or not ida_bytes.is_loaded(ea) or not any(ida_bytes.get_bytes(ea, size)):
        return

    main, lines = ida_lines.generate_disassembly(ea, MAX_ITEM_LINES, False, True)
    for line in lines[main + 1:]:
        match = LINE_PREFIX.match(line)
        if match is None:
            yield f"; {line}"
        elif match.group(2):
            yield f"{int(match.group(1), 16):x} {match.group(2)}"


def unexplored_rows(start, end, limit):
    if end - start > limit:
        return

    for row in range(start, end, BYTES_PER_ROW):
        data = ida_bytes.get_bytes(row, min(BYTES_PER_ROW, end - row)) or b""
        if any(data):
            yield f"{row:x} db {data.hex(' ')}"


def write_head(listing, entries, ea, hidden):
    flags = ida_bytes.get_flags(ea)
    size = ida_bytes.get_item_size(ea)
    chunk = ida_funcs.get_fchunk_start(ea)
    owner = ida_funcs.get_func_start(ea)
    name = ida_name.get_short_name(ea) if ida_bytes.has_name(flags) else None
    declaration = ida_typeinf.print_type(ea, ida_typeinf.PRTYPE_1LINE)
    label = f"{name}: " if name is not None and chunk != ea else ""

    if chunk == ea:
        kind = "FUNC" if owner == ea else "TAIL"
        end = chunk_end(ea)
        owner_name = ida_name.get_short_name(owner)
        listing.write("", f"; {kind} {ea:x} {end:x} {owner_name}")
        entries.append((listing.line, kind, ea, end, owner_name))

    if declaration:
        listing.write(f"; {declaration}")

    if hidden and not ida_bytes.is_code(flags) and not ida_bytes.is_off0(flags):
        listing.write(f"{ea:x} {label}db {size:#x} dup(?)")
    else:
        listing.write(f"{ea:x} {label}{first_line(ea)}")
        if ida_bytes.is_data(flags):
            listing.write(*further_lines(ea, size))

    return ea + size


def export_asm(folder, runtime):
    listing = Listing(folder, "ship_asm.txt")
    entries = []

    for segment in idautils.Segments():
        segment_end = idc.get_segm_end(segment)
        hidden = segment in runtime
        gap_limit = 0 if hidden else UNEXPLORED_GAP_LIMITS.get(permissions(segment), 0)
        listing.write("", f"; SEGMENT {segment:x} {segment_end:x} {idc.get_segm_name(segment)}")

        position = segment
        for ea in idautils.Heads(segment, segment_end):
            listing.write(*unexplored_rows(position, ea, gap_limit))
            position = write_head(listing, entries, ea, hidden)
        listing.write(*unexplored_rows(position, segment_end, gap_limit))

    listing.close()

    return entries


def export_pseudocode(folder):
    listing = Listing(folder, "ship_pseudocode.txt")
    decompiled = 0

    for count, ea in enumerate(idautils.Functions()):
        function = ida_hexrays.decompile(ea)
        if function is not None:
            decompiled += 1
            listing.write(f"; FUNC {ea:x} {ida_name.get_short_name(ea)}", *str(function).split("\n"), "")
        if count % 2048 == 0:
            ida_hexrays.clear_cached_cfuncs()
            print(f"pseudocode: {count} functions, {decompiled} decompiled", flush=True)

    listing.close()


def member_declaration(member):
    bit = f":{member.offset % 8}" if member.is_bitfield() else ""

    return f"    /* {member.offset // 8:#06x}{bit} */ {member.type._print(member.name)};\n"


def type_declaration(tif):
    name = tif.get_type_name()
    details = ida_typeinf.udt_type_data_t()
    if tif.is_typedef() or not tif.get_udt_details(details):
        flags = ida_typeinf.PRTYPE_DEF | ida_typeinf.PRTYPE_MULTI | ida_typeinf.PRTYPE_TYPE | ida_typeinf.PRTYPE_SEMI

        return tif._print(name, flags).strip()

    keyword = "union" if details.is_union else "struct"
    members = "".join(map(member_declaration, details))

    return f"{keyword} {name} // {tif.get_size():#x} bytes\n{{\n{members}}};"


def export_types(folder):
    library = ida_typeinf.get_idati()

    with text_file(folder / "types.h") as file:
        for ordinal in range(1, ida_typeinf.get_ordinal_limit(library)):
            tif = ida_typeinf.tinfo_t()
            if tif.get_numbered_type(library, ordinal):
                file.write(f"{type_declaration(tif)}\n\n")


def export_strings(folder, runtime):
    strings = idautils.Strings()
    strings.setup(strtypes=[ida_nalt.STRTYPE_C, ida_nalt.STRTYPE_C_16], minlen=4)

    with text_file(folder / "strings.txt") as file:
        file.write("; ea len type xrefs string\n")
        for string in strings:
            if idc.get_segm_start(string.ea) in runtime:
                continue
            text = str(string).encode("unicode_escape").decode()
            file.write(f"{string.ea:x} {string.length} {string.strtype} {xref_count(string.ea)} {text}\n")


def xref_count(ea):
    return sum(1 for _ in idautils.XrefsTo(ea))


def export_segments(folder):
    with text_file(folder / "segments.txt") as file:
        file.write(f"; input {ida_nalt.get_root_filename()} imagebase {ida_nalt.get_imagebase():x}\n")
        for segment in idautils.Segments():
            kind = idc.get_segm_attr(segment, idc.SEGATTR_TYPE)
            perm = idc.get_segm_attr(segment, idc.SEGATTR_PERM)
            file.write(f"{segment:x} {idc.get_segm_end(segment):x} {idc.get_segm_name(segment)} type={kind} perm={perm}\n")


def import_module_name(index):
    # A dumped import table can hold a module name that is not text.
    try:
        return ida_nalt.get_import_module_name(index) or "?"
    except UnicodeDecodeError:
        return "?"


def export_imports(folder):
    with text_file(folder / "imports.txt") as file:
        file.write("; ea module ordinal name\n")
        for index in range(ida_nalt.get_import_module_qty()):
            module = import_module_name(index)

            def write_import(ea, name, ordinal):
                file.write(f"{ea:x} {module} {ordinal} {name or f'#{ordinal}'}\n")

                return True

            ida_nalt.enum_import_names(index, write_import)


def export_exports(folder):
    with text_file(folder / "exports.txt") as file:
        file.write("; ordinal ea name\n")
        for _, ordinal, ea, name in idautils.Entries():
            file.write(f"{ordinal} {ea:x} {name or f'#{ordinal}'}\n")


def export_func_index(folder, entries):
    with text_file(folder / "func_index.txt") as file:
        for line, kind, start, end, name in entries:
            file.write(f"{line}:; {kind} {start:x} {end:x} {name}\n")


def export_funcs(folder):
    with text_file(folder / "funcs.txt") as file:
        file.write("; start end size xrefs_to name\n")
        for ea in idautils.Functions():
            end = ida_funcs.get_func(ea).end_ea
            file.write(f"{ea:x} {end:x} {end - ea:x} {xref_count(ea)} {ida_name.get_short_name(ea)}\n")


def name_kind(ea):
    if not ida_bytes.is_code(ida_bytes.get_flags(ea)):
        return "data"

    return "func" if ida_funcs.get_func_start(ea) == ea else "code"


def export_names(folder):
    with text_file(folder / "names.txt") as file:
        file.write("; ea kind name\n")
        for ea, _ in idautils.Names():
            file.write(f"{ea:x} {name_kind(ea)} {ida_name.get_short_name(ea)}\n")


def pointer_reader():
    if ida_ida.inf_is_64bit():
        return 8, ida_bytes.get_qword

    return 4, ida_bytes.get_dword


def export_pointer_tables(folder, runtime):
    size, read = pointer_reader()
    starts = set(idautils.Functions())

    with text_file(folder / "ptr_tables.txt") as file:
        file.write("; table_ea count first_target name\n")
        for segment in idautils.Segments():
            if "x" in permissions(segment) or segment in runtime:
                continue
            ea = (segment + size - 1) // size * size
            end = idc.get_segm_end(segment)
            while ea + size <= end:
                count = 0
                while ea + (count + 1) * size <= end and read(ea + count * size) in starts:
                    count += 1
                if count >= MIN_TABLE_POINTERS:
                    name = ida_name.get_short_name(ea) if ida_bytes.has_name(ida_bytes.get_flags(ea)) else ""
                    file.write(f"{ea:x} {count} {read(ea):x} {name}\n")
                ea += max(count, 1) * size


def main():
    folder = pathlib.Path(idc.ARGV[1])
    folder.mkdir(parents=True, exist_ok=True)
    ida_auto.auto_wait()
    show_names_only()
    runtime = forget_runtime_contents() if MEMORY_DUMP in idc.ARGV[2:] else frozenset()

    export_segments(folder)
    export_imports(folder)
    export_exports(folder)
    export_types(folder)
    export_strings(folder, runtime)
    export_names(folder)
    export_funcs(folder)
    export_pointer_tables(folder, runtime)
    export_func_index(folder, entries := export_asm(folder, runtime))
    export_pseudocode(folder)


try:
    main()
    status = 0
except BaseException:
    traceback.print_exc()
    status = 1

# Without this the exit would save the database with the display settings changed above.
ida_loader.set_database_flag(ida_loader.DBFL_KILL)
ida_pro.qexit(status)

import argparse
import lzma
import sys

from asm_slice import DUMPS, LISTINGS, ROOT, unpack

PART_SIZE = 90_000_000  # GitHub rejects files over 100 MB


def split_packed(folder, name):
    packed = folder / f"{name}.xz"
    for part in folder.glob(f"{name}.xz.[0-9][0-9][0-9]"):
        part.unlink()
    if packed.stat().st_size <= PART_SIZE:
        return 1
    count = 0
    with open(packed, "rb") as source:
        while chunk := source.read(PART_SIZE):
            (folder / f"{name}.xz.{count:03}").write_bytes(chunk)
            count += 1
    packed.unlink()

    return count


def pack(dump):
    folder = ROOT / DUMPS[dump]
    for name in LISTINGS:
        path = folder / name
        if not path.exists():
            continue
        temporary = folder / f"{name}.xz.tmp"
        with open(path, "rb") as source, lzma.open(temporary, "wb", preset=6) as target:
            while chunk := source.read(1 << 20):
                target.write(chunk)
        temporary.replace(folder / f"{name}.xz")
        parts = split_packed(folder, name)
        (folder / f"{name}.stamp").unlink(missing_ok=True)
        print(f"{dump}: {name} packed into {parts} file(s)", flush=True)


def main():
    parser = argparse.ArgumentParser(description="Pack ship_asm.txt and ship_pseudocode.txt for git, or unpack them for asm_slice.py and rg.")
    parser.add_argument("action", choices=["pack", "unpack"], help="pack writes <listing>.xz, split into .000, .001 ... when it is over 90 MB")
    parser.add_argument("dumps", nargs="*", help=f"one or more of {', '.join(DUMPS)}. Default: all dumps")
    args = parser.parse_args()
    for dump in args.dumps:
        if dump not in DUMPS:
            parser.error(f"unknown dump {dump}")
    dumps = args.dumps or [dump for dump in DUMPS if (ROOT / DUMPS[dump]).exists()]

    for dump in dumps:
        if args.action == "pack":
            pack(dump)
        else:
            for name in LISTINGS:
                unpack(ROOT / DUMPS[dump], name)


if __name__ == "__main__":
    sys.stdout.reconfigure(errors="replace")
    main()

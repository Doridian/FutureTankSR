#!/usr/bin/env python3
"""A first draft of C for a piece of data: its initializer, from the
original executable.

    tools/data_c.py [<v>] <symbol or address> [size] [--type s32|u32|s16|u16|s8|u8]

Reads the bytes at the symbol's address in the original (the symbol's
address: D_<address>, or the build's map, or vermap.eu.txt's in eu), as
many as `size` (default: up to the next symbol in the build's map), and
prints them as `<type> NAME[n] = { ... };` (the default type: s32 words
when the size and address allow it).  A word that is the address of a
symbol in the image (a pointer: a function, a string, another table) is
printed as that symbol's name, so the C points at it instead of at a
number; all-zero data prints as `= { 0 }`.  Type it properly before it
goes into src/: a struct array, a string, a table of function pointers.
"""
import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fdiff  # noqa: E402
import layout  # noqa: E402

ROOT = layout.ROOT
TYPES = {"s32": (4, True), "u32": (4, False), "s16": (2, True), "u16": (2, False), "s8": (1, True), "u8": (1, False)}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("args", nargs="+")
    ap.add_argument("--type")
    a = ap.parse_args()
    args = a.args
    have = open(os.path.join(ROOT, ".version")).read().strip() if os.path.exists(os.path.join(ROOT, ".version")) else "us"
    v = args.pop(0) if args[0] in layout.VERSIONS else have
    what = args[0]
    syms = fdiff.read_map(os.path.join(ROOT, "build", v, f"sr.{v}.map"))
    by_name = {n: x for x, n in syms}
    by_addr = {}
    for x, n in syms:
        by_addr.setdefault(x, n)
    names = fdiff.name_addresses(v)
    if re.fullmatch(r"(0x)?[0-9A-Fa-f]{8}", what):
        addr, name = int(what, 16), f"D_{int(what, 16):08X}"
    else:
        name = what
        addr = fdiff.original_address(v, what, names) or by_name.get(what)
        if addr is None:
            sys.exit(f"no address for {what} in {v}")
    if len(args) > 1:
        size = int(args[1], 0)
    else:
        later = sorted(x for x, _ in syms if x > addr)
        if not later:
            sys.exit("give the size")
        size = later[0] - addr
    an = layout.analyse(v)
    image = open(os.path.join(ROOT, "assets", "disc", "files", layout.EXE[v]), "rb").read()
    start = addr - an["t_addr"] + 0x800
    if not 0x800 <= start < len(image):
        sys.exit(f"0x{addr:08X} isn't in the image's file (bss?): its C is `{name}[...];` with no initializer")
    data = image[start:start + size]
    t = a.type or ("s32" if size % 4 == 0 and addr % 4 == 0 else "u8")
    width, signed = TYPES[t]
    n = size // width
    if not any(data):
        print(f"{t} {name}[{n}] = {{ 0 }};")
        return
    lo, hi = an["t_addr"], an["bss_end"]
    vals = []
    for i in range(n):
        x = int.from_bytes(data[i * width:(i + 1) * width], "little", signed=signed)
        if width == 4 and lo <= (x & 0xFFFFFFFF) < hi and (x & 0xFFFFFFFF) in by_addr:
            vals.append(by_addr[x & 0xFFFFFFFF])
        elif width == 4 and lo <= (x & 0xFFFFFFFF) < hi:
            vals.append(f"0x{x & 0xFFFFFFFF:08X} /* an address: give it a symbol */")
        else:
            vals.append(str(x) if abs(x) < 10 else f"{'-' if x < 0 else ''}0x{abs(x):X}")
    rows = [", ".join(vals[i:i + 8]) for i in range(0, len(vals), 8)]
    print(f"{t} {name}[{n}] = {{\n    " + ",\n    ".join(rows) + ",\n};")


if __name__ == "__main__":
    main()

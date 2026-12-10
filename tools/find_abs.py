#!/usr/bin/env python3
"""List what in the linked executable still points into it without a
relocation, i.e. what a shifted build would leave behind.

  find_abs.py <version> [elf]

Adapted from Fuse64's tool of the same name.  The ELF
(build/<v>/sr.<v>.elf by default) must be linked with --emit-relocs, as the
Makefile does.  The executable's image and its bss move; the kernel's RAM
below it and the hardware's addresses don't.  Reported:

- a lui with no R_MIPS_HI16 whose pair (the next instruction that uses its
  register as a base or adds an immediate to it, before the register is
  written again) makes an address in the image; a lui with no such pair is
  reported when its own value is in it;
- a word in a data section that holds such an address and has no R_MIPS_32;
- a relocation against an absolute symbol whose value is in the image: it
  links, but it won't move.

Constants that merely look like addresses show up too; the report is for a
look by hand.
"""
import bisect
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402

CROSS = "mips-linux-gnu-"


def run(*args):
    return subprocess.run(args, capture_output=True, check=True).stdout


# opcodes that take rs + a 16-bit signed immediate: addiu, loads, stores,
# lwc2/swc2 (the GTE's)
LO_OPS = {0x09, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x32, 0x3A}


def writes(w):
    """The register an instruction writes, as far as pairing cares."""
    op = w >> 26
    if op == 0:
        return (w >> 11) & 31
    if op in (0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26):
        return (w >> 16) & 31
    if op == 3:
        return 31
    return None


CONSTANT = -1


def pair(data, off, end):
    """The address a lui at data[off] makes with its pair, or None."""
    w = struct.unpack_from("<I", data, off)[0]
    reg, hi = (w >> 16) & 31, (w & 0xFFFF) << 16
    for o in range(off + 4, min(end, off + 4 * 64), 4):
        x = struct.unpack_from("<I", data, o)[0]
        op, rs = x >> 26, (x >> 21) & 31
        if op in LO_OPS and rs == reg:
            lo = x & 0xFFFF
            return (hi + (lo - 0x10000 if lo & 0x8000 else lo)) & 0xFFFFFFFF
        if op == 0x0D and rs == reg:  # ori: a constant, not an address
            return CONSTANT
        if x == 0x03E00008 or writes(x) == reg:
            return None
    return None


def main():
    version = sys.argv[1]
    elf = sys.argv[2] if len(sys.argv) > 2 else f"build/{version}/sr.{version}.elf"
    a = layout.analyse(version)
    lo, hi = a["t_addr"], a["bss_end"]

    def movable(v):
        return lo <= v <= hi

    relocs = {}
    rsyms = []
    sect = None
    for line in run(CROSS + "readelf", "-rW", elf).decode().splitlines():
        m = re.match(r"Relocation section '\.rel(\.\S+)'", line)
        if m:
            sect = m.group(1)
            continue
        p = line.split()
        if sect and len(p) >= 3 and re.fullmatch(r"[0-9a-f]{8}", p[0]) and p[2].startswith("R_MIPS_"):
            relocs.setdefault((sect, int(p[0], 16)), set()).add(p[2])
            if len(p) >= 5:
                rsyms.append((sect, int(p[0], 16), p[2], p[4]))
    if not relocs:
        sys.exit(f"{elf} has no relocations; link it with --emit-relocs")

    sects = []
    for line in run(CROSS + "readelf", "-SW", elf).decode().splitlines():
        m = re.match(r"\s*\[\s*\d+\] (\S+)\s+PROGBITS\s+([0-9a-f]+) [0-9a-f]+ ([0-9a-f]+) \S+\s+(\S+)", line)
        if m and "A" in m.group(4):
            sects.append((m.group(1), int(m.group(2), 16), int(m.group(3), 16)))

    syms = {}
    absolute = {}
    ranges = {}
    for line in run(CROSS + "objdump", "-tw", elf).decode().splitlines():
        p = line.split()
        if len(p) >= 4 and re.fullmatch(r"[0-9a-f]{8}", p[0]) and "*ABS*" in p:
            absolute[p[-1]] = int(p[0], 16)
        elif len(p) >= 6 and re.fullmatch(r"[0-9a-f]{8}", p[0]):
            syms.setdefault(p[-3] if p[-3].startswith(".") else p[-2], []).append((int(p[0], 16), p[-1]))
        m = re.match(r"([0-9a-f]{8}) .* main_TEXT_(START|END)$", line)
        if m:
            ranges[m.group(2)] = int(m.group(1), 16)
    for v in syms.values():
        v.sort()

    def where(name, addr):
        lst = syms.get(name, [])
        i = bisect.bisect_right(lst, (addr, "\xff")) - 1
        return f"{lst[i][1]}+0x{addr - lst[i][0]:X}" if i >= 0 else f"0x{addr:08X}"

    t0, t1 = ranges.get("START", 0), ranges.get("END", 0)
    found = 0
    for name, vma, size in sects:
        if name == ".header":
            continue
        data = run(CROSS + "objcopy", "-O", "binary", "--only-section", name, elf, "/dev/stdout")
        for off in range(0, len(data) - 3, 4):
            w = struct.unpack("<I", data[off:off + 4])[0]
            addr = vma + off
            r = relocs.get((name, addr), ())
            if t0 <= addr < t1:
                if w >> 26 == 0x0F and "R_MIPS_HI16" not in r:
                    full = pair(data, off, t1 - vma)
                    if full == CONSTANT:
                        continue
                    if movable(full if full is not None else (w & 0xFFFF) << 16):
                        what = f"0x{full:08X}" if full is not None else "unpaired"
                        print(f"{where(name, addr)}: lui 0x{w & 0xFFFF:X} ({what})")
                        found += 1
            elif movable(w) and "R_MIPS_32" not in r:
                print(f"{where(name, addr)}: .word 0x{w:08X}")
                found += 1
    seen = set()
    for name, addr, typ, sym in rsyms:
        if sym in absolute and movable(absolute[sym]) and (sym, typ) not in seen:
            seen.add((sym, typ))
            print(f"{where(name, addr)}: {typ} against absolute {sym} = 0x{absolute[sym]:08X}")
            found += 1
    print(f"{elf}: {found} found", file=sys.stderr)


if __name__ == "__main__":
    main()

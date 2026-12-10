#!/usr/bin/env python3
"""Diff one function between the original executable and the build.

    tools/fdiff.py <function> [--version us] [--make] [-a]

A lighter stand-in for asm-differ (`tools/asm-differ/diff.py -mwo
<function>`, configured by diff_settings.py): finds the function in the
link map, disassembles the same function out of both executables and
prints a unified diff; exits 0 when the bytes are the same.  The
original's range is where the function is in the original (its name's
address: us's `func_8005823C` in us, vermap.eu.txt's in eu, the libraries'
from symbol_addrs) up to where the next symbol of the build's map is in the
original, so a function that came out longer or shorter still diffs
against itself.  Branch targets are shown relative to the function and the
targets of j/jal masked; -a shows every word's bytes as well.

The original is assets/disc/files/<exe> (extracted), the build
build/<v>/<exe>; the version is the one asm/ is extracted for (.version).
"""

import argparse
import difflib
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402

ROOT = layout.ROOT
OBJDUMP = "mips-linux-gnu-objdump"
SYMBOL = re.compile(r"^\s+0x([0-9a-f]{8})\s+([A-Za-z_.$][\w.$]*)$")
ADDR_NAME = re.compile(r"^(?:func|D|jtbl)_([0-9A-F]{8})(?:_(\w+))?$")
SYM_LINE = re.compile(r"^\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;")


def read_map(path):
    """[(vram, name)] of the image's symbols, in address order."""
    out = []
    with open(path) as f:
        for line in f:
            m = SYMBOL.match(line)
            if m and not m.group(2).endswith(".NON_MATCHING") and "=" not in line:
                a = int(m.group(1), 16)
                if 0x80010000 <= a < 0x80200000:
                    out.append((a, m.group(2)))
    return sorted(set(out))


def name_addresses(v):
    """{name: address in the original} from the symbol files splat read."""
    out = {}
    files = [f"symbol_addrs.{v}.txt"] + ([f"vermap.{v}.txt"] if v != "us" else [])
    for fn in files:
        p = os.path.join(ROOT, fn)
        if os.path.exists(p):
            for line in open(p):
                m = SYM_LINE.match(line)
                if m:
                    out.setdefault(m.group(1), int(m.group(2), 16))
    return out


def original_address(v, name, names):
    if name in names:
        return names[name]
    m = ADDR_NAME.match(name)
    if m and (m.group(2) == v or (v == "us" and m.group(2) is None)):
        return int(m.group(1), 16)
    return None


RELOC = re.compile(r"^([0-9a-f]{8})\s+[0-9a-f]+\s+(R_MIPS_\w+)\s")
MASKS = {"R_MIPS_HI16": 0xFFFF, "R_MIPS_LO16": 0xFFFF, "R_MIPS_GPREL16": 0xFFFF, "R_MIPS_26": 0x3FFFFFF}


def relocated(elf, start, end):
    """{offset in the function: mask} of the build's relocated fields."""
    out = subprocess.run(["mips-linux-gnu-readelf", "-rW", elf], capture_output=True, text=True).stdout
    masks = {}
    for line in out.splitlines():
        m = RELOC.match(line)
        if m and m.group(2) in MASKS and start <= int(m.group(1), 16) < end:
            masks[int(m.group(1), 16) - start] = MASKS[m.group(2)]
    return masks


def disasm(image, t_addr, start, end, masks):
    off = lambda a: a - t_addr + 0x800  # noqa: E731
    out = subprocess.run(
        [OBJDUMP, "-D", "-z", "-b", "binary", "-m", "mips:3000", "-EL",
         f"--start-address={off(start)}", f"--stop-address={off(end)}", image],
        check=True, capture_output=True, text=True).stdout
    lines = []
    for line in out.splitlines():
        m = re.match(r"^\s*([0-9a-f]+):\s+([0-9a-f]{8})\s+(.*)$", line)
        if not m:
            continue
        rel = int(m.group(1), 16) - off(start)
        text = m.group(3)
        word = m.group(2)  # the instruction word, as a number
        w = int(word, 16)
        if w >> 26 in (2, 3):
            text = re.sub(r"0x[0-9a-f]+$", "(target)", text)
            word = "........"
        elif masks.get(rel) == 0xFFFF:
            # an address the linker fills in: compared by the sha1, not here
            text = re.sub(r"(-?0x[0-9a-f]+|-?\d+)(\(\w+\))?$", lambda t: "(reloc)" + (t.group(2) or ""), text)
            word = word[:4] + "...."
        elif re.match(r"b\w*\s", text):
            text = re.sub(r"\b0x([0-9a-f]+)$",
                          lambda t: f"+{int(t.group(1), 16) - off(start):#x}", text)
        lines.append((rel, word, text))
    return lines


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("function")
    have = open(os.path.join(ROOT, ".version")).read().strip() if os.path.exists(os.path.join(ROOT, ".version")) else "us"
    ap.add_argument("--version", default=have)
    ap.add_argument("--make", action="store_true", help="make first (the sha1 check may fail)")
    ap.add_argument("-a", action="store_true", help="show the words' bytes too")
    args = ap.parse_args()
    v = args.version
    exe = layout.EXE[v]
    build = os.path.join(ROOT, "build", v)
    mine_img = os.path.join(build, exe)
    if args.make:
        subprocess.run(["make", "-s", f"VERSION={v}", f"build/{v}/sr.{v}.elf"], cwd=ROOT)
        subprocess.run(["make", "-s", f"VERSION={v}", f"build/{v}/{exe}"], cwd=ROOT,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if not os.path.exists(mine_img):
        sys.exit(f"build/{v}/{exe} isn't there: make VERSION={v}")
    srcs = [os.path.join(d, f) for top in ("src", "include") for d, _, fs in os.walk(os.path.join(ROOT, top))
            for f in fs]
    if any(os.path.getmtime(s) > os.path.getmtime(mine_img) for s in srcs):
        sys.exit(f"build/{v}/{exe} is older than src/ or include/: the last build failed, or make first (--make)")
    syms = read_map(os.path.join(build, f"sr.{v}.map"))
    where = {n: a for a, n in syms}
    if args.function not in where:
        sys.exit(f"{args.function} isn't in build/{v}/sr.{v}.map")
    names = name_addresses(v)
    t_addr = layout.analyse(v)["t_addr"]
    start = where[args.function]
    later = sorted(a for a, n in syms if a > start)
    end = later[0] if later else start + 4
    nxt = next(n for a, n in syms if a == end) if later else None
    o_start = original_address(v, args.function, names)
    if o_start is None:
        o_start = start
    o_end = original_address(v, nxt, names) if nxt else None
    if o_end is None or o_end <= o_start:
        o_end = o_start + (end - start)
    orig = os.path.join(ROOT, "assets", "disc", "files", exe)
    masks = relocated(os.path.join(build, f"sr.{v}.elf"), start, end)
    base = disasm(orig, t_addr, o_start, o_end, masks)
    mine = disasm(mine_img, t_addr, start, end, masks)
    fmt = (lambda x: f"{x[0]:5x}: {x[1]}  {x[2]}") if args.a else (lambda x: f"{x[0]:5x}: {x[2]}")
    a, b = [fmt(x) for x in base], [fmt(x) for x in mine]
    if [(w, t) for _, w, t in base] == [(w, t) for _, w, t in mine]:
        print(f"{args.function}: OK (0x{end - start:X} bytes)")
        return
    diff = difflib.unified_diff([x.split(": ", 1)[1] for x in a], [x.split(": ", 1)[1] for x in b],
                                "original", "build", lineterm="", n=3)
    print("\n".join(diff))
    words = sum(1 for (_, w1, _), (_, w2, _) in zip(base, mine) if w1 != w2) + abs(len(base) - len(mine))
    print(f"{args.function}: {words} words differ (0x{o_end - o_start:X} bytes original, 0x{end - start:X} built)")
    sys.exit(1)


if __name__ == "__main__":
    main()

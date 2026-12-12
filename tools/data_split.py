#!/usr/bin/env python3
"""The C objects' data against data_split.txt (docs/DECOMPILING.md, "Data").

    data_split.py <v>                  check every built C object
    data_split.py <v> --add OBJECT     print OBJECT's data_split.txt lines
                                       from its build (add them by hand)
    data_split.py <v> --prelink OUT O..   (make) check, then write OUT:
                                       undefined_syms_auto.<v>.txt less what
                                       the C objects O.. define

data_split.txt says where each C object's `.rodata`, `.data`, `.sdata`,
`.sbss` and `.bss` go and how big they are; tools/layout.py cuts them out of
the asm (objects.<v>.txt's pieces).  The sizes are the compiler's: this
reads them from build/<v>/src/<object>.c.o.  A C object may have data only
in the sections placed for it: anything else would land wherever splat's
linker script puts the object's leftovers (or nowhere), so the check fails
on it, with the size to add.  Commons (`int x;`, --use-comm-section) are
not the object's: whatever defines them places them.

--add prints a line per section the object has, with its size, its us
address (objects.us.txt's piece for the object if it has one there, else
the address in the name of the section's first symbol, `D_801DF804`) and
eu's (vermap.eu.txt's for that name, or objects.eu.txt's piece).  Check
the addresses against the asm before adding them; then `tools/layout.py
us && tools/layout.py eu`, and extract again.
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402

ROOT = layout.ROOT
READELF = "mips-linux-gnu-readelf"
ELF_SECTION = {".rodata": "rdata", ".data": "data", ".sdata": "sdata", ".sbss": "sbss", ".bss": "bss"}
ADDR_NAME = re.compile(r"^(?:D|jtbl|func)_([0-9A-F]{8})$")


def obj_path(v, obj):
    return os.path.join(ROOT, "build", v, "src", obj + ".c.o")


def sections(path):
    """{section (data_split's name): size} of an object's data sections,
    and [(section, offset, name)] of its global and local data symbols."""
    out = subprocess.run([READELF, "-SW", path], capture_output=True, text=True, check=True).stdout
    sizes, index = {}, {}
    for line in out.splitlines():
        m = re.match(r"\s*\[\s*(\d+)\]\s+(\S+)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)", line)
        if m and m.group(2) in ELF_SECTION:
            index[int(m.group(1))] = ELF_SECTION[m.group(2)]
            if int(m.group(3), 16):
                sizes[ELF_SECTION[m.group(2)]] = int(m.group(3), 16)
    out = subprocess.run([READELF, "-sW", path], capture_output=True, text=True, check=True).stdout
    syms = []
    for line in out.splitlines():
        f = line.split()
        if len(f) == 8 and f[3] in ("OBJECT", "NOTYPE") and f[6].isdigit() and int(f[6]) in index:
            syms.append((index[int(f[6])], int(f[1], 16), f[7]))
    return sizes, sorted(syms)


def defined_globals(path):
    out = subprocess.run([READELF, "-sW", path], capture_output=True, text=True, check=True).stdout
    names = set()
    for line in out.splitlines():
        f = line.split()
        if len(f) == 8 and f[4] == "GLOBAL" and f[6] not in ("UND", "COM"):
            names.add(f[7])
    return names


def c_objects():
    """Every object src/ has C for (the port's alone not counted)."""
    out = []
    for d, _, files in os.walk(os.path.join(ROOT, "src")):
        for f in files:
            if f.endswith(".c"):
                out.append(os.path.relpath(os.path.join(d, f), os.path.join(ROOT, "src"))[:-2])
    return sorted(o for o in out if o not in layout.PORT_ONLY_C)


def check(v, objs=None):
    """Problems: [str]."""
    placed = {}
    for obj, sec, addr, size in layout.data_split(v):
        placed[(obj, sec)] = size
    bad = []
    for obj in objs if objs is not None else c_objects():
        path = obj_path(v, obj)
        if not os.path.exists(path):
            bad.append(f"{obj}: {os.path.relpath(path, ROOT)} not built")
            continue
        have, _ = sections(path)
        for sec in layout.SECTIONS:
            want = placed.get((obj, sec))
            got = have.get(sec)
            if want is None and got:
                bad.append(f"{obj}: has 0x{got:X} bytes of {sec} that data_split.txt doesn't place "
                           f"(tools/data_split.py {v} --add {obj}; or keep it extern)")
            elif want is not None and got != want:
                bad.append(f"{obj}: data_split.txt has {sec} 0x{want:X}, the build 0x{got or 0:X}")
    return bad


def prelink(v, out, paths):
    objs = [os.path.relpath(p, os.path.join(ROOT, "build", v, "src"))[:-4] for p in paths]
    bad = check(v, objs)
    if bad:
        sys.exit("data_split.txt:\n  " + "\n  ".join(bad))
    defined = set()
    for p in paths:
        defined |= defined_globals(p)
    # where each C object's data symbols land: data_split's address plus the
    # symbol's offset in its section
    where = {(obj, sec): addr for obj, sec, addr, _ in layout.data_split(v)}
    spans = [(addr, addr + size) for _, _, addr, size in layout.data_split(v)]
    c_syms = []
    for obj, p in zip(objs, paths):
        for sec, off, name in sections(p)[1]:
            if (obj, sec) in where and name in defined:
                c_syms.append((where[(obj, sec)] + off, name))
    c_syms.sort()
    src = os.path.join(ROOT, f"undefined_syms_auto.{v}.txt")
    lines = open(src).read().splitlines(keepends=True)
    keep = []
    for line in lines:
        m = re.match(r"\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;", line)
        if m and m.group(1) in defined:
            continue
        if m and any(b <= int(m.group(2), 16) < e for b, e in spans):
            # a reference from asm/ into the middle of C data: relative to the
            # C's symbol below it, so it moves with it
            val = int(m.group(2), 16)
            below = [(a, n) for a, n in c_syms if a <= val]
            if not below:
                sys.exit(f"{m.group(1)}: in C data, but no C symbol at or below 0x{val:08X}")
            a, n = below[-1]
            line = f"{m.group(1)} = {n} + 0x{val - a:X};\n"
        keep.append(line)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w") as f:
        # without it ld makes "sym + 0x13" outside an output section an
        # absolute symbol (its value still moves, but find_abs can't tell);
        # with it the result keeps sym's section
        f.write('LD_FEATURE("SANE_EXPR")\n')
        f.writelines(keep)


def vermap_addr(v, name):
    p = os.path.join(ROOT, f"vermap.{v}.txt")
    if not os.path.exists(p):
        return None
    for line in open(p):
        m = re.match(rf"{re.escape(name)} = 0x([0-9A-F]+);", line)
        if m:
            return int(m.group(1), 16)
    return None


def add(v, obj):
    path = obj_path(v, obj)
    if not os.path.exists(path):
        sys.exit(f"{os.path.relpath(path, ROOT)} not built (make VERSION={v}: the link may fail, the object is there)")
    have, syms = sections(path)
    pieces = {}
    for w in layout.VERSIONS:
        objs = layout.read_objects(w) or []
        pieces[w] = {s: st[s] for name, _, st in objs if name == obj for s in st}
    if not have:
        print(f"# {obj}: no data")
    for sec in layout.SECTIONS:
        if sec not in have:
            continue
        addrs = {}
        first = next(((o, n) for s, o, n in syms if s == sec and not n.startswith("$")), None)
        for w in layout.VERSIONS:
            a = pieces[w].get(sec)
            if a is None and first is not None:
                off, name = first
                m = ADDR_NAME.match(name)
                base = int(m.group(1), 16) if (m and w == "us") else vermap_addr(w, name) if w != "us" else None
                a = base - off if base is not None else None
            addrs[w] = f"0x{a:08X}" if a is not None else "?"
        print(f"{obj:9} {sec:8} 0x{have[sec]:<6X}" + "  ".join(f"{addrs[w]:10}" for w in layout.VERSIONS))


def main():
    args = sys.argv[1:]
    if not args or args[0] not in layout.VERSIONS:
        sys.exit(__doc__)
    v = args[0]
    if len(args) > 1 and args[1] == "--prelink":
        prelink(v, args[2], args[3:])
    elif len(args) > 1 and args[1] == "--add":
        add(v, args[2])
    else:
        bad = check(v)
        if bad:
            sys.exit("data_split.txt:\n  " + "\n  ".join(bad))
        print(f"data_split.txt: every C object's data placed and sized ({v})")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""How much of the executable is C: tools/progress.py [us|eu ...] [-v]

Per version (default both), from its build's map (build/<v>/sr.<v>.map:
`make VERSION=<v>` first): the game's text in bytes, C and asm, per object
(-v) and in total; then the game's data that C defines (data_split.txt).
A function is C when its object is src/<object>.c and it isn't one of the
file's INCLUDE_ASM lines; its size is the distance to the next symbol in
the map.  The game's objects are those before the libraries
(lib_objects.<v>.txt), less crt0 (32B4, Psy-Q's); 53BF0 is handwritten
asm and stays asm (its src/53BF0.c is the port's, not counted: a line says
so).  The libraries' code is Psy-Q's, matched by signature
(docs/LIBRARIES.md): not counted.  Last, the `/* fake:` markers in
src/ (docs/DECOMPILING.md, "Fakes"): C that matches only so, to burn
down.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402

ROOT = layout.ROOT
CRT0 = "32B4"
INCLUDE_ASM = re.compile(r'^\s*INCLUDE_ASM\("[^"]*",\s*(\w+)\);', re.M)


def lib_start(v):
    with open(os.path.join(ROOT, f"lib_objects.{v}.txt")) as f:
        for line in f:
            if line.startswith("0x"):
                return int(line.split()[0], 16)
    raise SystemExit(f"lib_objects.{v}.txt has no objects")


def text_pieces(v):
    """[(object, 'asm'|'c', start, size)] of the map's .text inputs, and
    [(address, name)] of its symbols."""
    path = os.path.join(ROOT, "build", v, f"sr.{v}.map")
    if not os.path.exists(path):
        raise SystemExit(f"no build/{v}/sr.{v}.map: make VERSION={v}")
    pieces, syms = [], []
    sec = None
    for line in open(path):
        m = re.match(r"^ (\.\w+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+build/\w+/(asm|src)/(.+)\.[sc]\.o$", line)
        if m:
            sec = m.group(1)
            if sec == ".text" and int(m.group(3), 16):
                pieces.append((m.group(5), "c" if m.group(4) == "src" else "asm",
                               int(m.group(2), 16), int(m.group(3), 16)))
            continue
        m = re.match(r"^\s+0x([0-9a-f]{8})\s+(\w+)$", line)
        if m:
            syms.append((int(m.group(1), 16), m.group(2)))
    return pieces, sorted(set(syms))


def progress(v, verbose):
    pieces, syms = text_pieces(v)
    end_lib = lib_start(v)
    game = [p for p in pieces if p[2] < end_lib and p[0] != CRT0 and "/" not in p[0]]
    total = c_total = 0
    rows = []
    for obj, kind, start, size in game:
        c = 0
        if kind == "c":
            asm = set(INCLUDE_ASM.findall(open(layout.c_source(obj)).read()))
            inside = [(a, n) for a, n in syms if start <= a < start + size]
            for i, (a, n) in enumerate(inside):
                nxt = inside[i + 1][0] if i + 1 < len(inside) else start + size
                if n not in asm and not n.startswith(".L"):
                    c += nxt - a
        total += size
        c_total += c
        rows.append((obj, size, c))
    print(f"{v}: game text {c_total:#x} of {total:#x} bytes C ({100 * c_total / total:.2f}%), "
          f"{sum(1 for _, s, c in rows if c == s)} of {len(rows)} objects all C")
    if verbose:
        for obj, size, c in rows:
            print(f"  {obj:8} {size:#8x}  C {c:#7x}  {100 * c / size:6.2f}%")
    data = layout.data_split(v)
    if data:
        print(f"{v}: game data C: {sum(s for *_, s in data):#x} bytes in {len(data)} pieces")


FAKE = re.compile(r"/\*\s*fake:")


def fakes():
    """{object: count} of the `/* fake:` markers in src/."""
    out = {}
    src = os.path.join(ROOT, "src")
    for name in sorted(os.listdir(src)):
        if name.endswith(".c"):
            with open(os.path.join(src, name)) as f:
                n = len(FAKE.findall(f.read()))
            if n:
                out[name[:-2]] = n
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("-")]
    verbose = "-v" in sys.argv[1:]
    for v in args or list(layout.VERSIONS):
        progress(v, verbose)
    for obj in layout.PORT_ONLY_C:
        if os.path.exists(layout.c_source(obj)):
            print(f"{obj}: handwritten asm, kept; the port has C for it (src/{obj}.c, "
                  f"make port-equiv-check), not counted above")
    marks = fakes()
    print(f"fakes: {sum(marks.values())} /* fake: markers to burn down"
          + (" (" + ", ".join(f"{o} {n}" for o, n in marks.items()) + ")" if marks else ""))


if __name__ == "__main__":
    main()

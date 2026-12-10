#!/usr/bin/env python3
"""Start the C file of an object: every function still INCLUDE_ASM.

    tools/c_stub.py <object> [<object> ...]

<object> is the object's name in objects.<v>.txt, as asm/ has it: `48A24`
(asm/48A24.s), `libspu/s_ini`.  Writes src/<object>.c with an
`INCLUDE_ASM("asm/nonmatchings/<object>", <function>);` line per function,
in the order of asm/<object>.s, which must be extracted (as us: the names
are us's, and vermap.eu.txt gives eu's asm the same ones).  Then
`tools/layout.py us && tools/layout.py eu` (the object becomes a `c`
subsegment because its file exists) and `make extract`, so that splat
writes each function to asm/nonmatchings/<object>/ (docs/DECOMPILING.md,
"The loop").
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GLABEL = re.compile(r"^glabel (\w+)")


def stub(obj):
    asm = ROOT / "asm" / f"{obj}.s"
    if not asm.exists():
        sys.exit(f"{asm.relative_to(ROOT)} is missing (not extracted, or already C)")
    funcs = [m.group(1) for line in asm.read_text().splitlines()
             if (m := GLABEL.match(line))]
    if not funcs:
        sys.exit(f"{asm.relative_to(ROOT)} has no functions")
    lines = ['#include "common.h"', ""]
    for f in funcs:
        lines.append(f'INCLUDE_ASM("asm/nonmatchings/{obj}", {f});')
        lines.append("")
    return "\n".join(lines)


def main():
    objs = sys.argv[1:]
    if not objs or objs[0].startswith("-"):
        sys.exit(__doc__)
    have = (ROOT / ".version").read_text().strip() if (ROOT / ".version").exists() else None
    if have != "us":
        sys.exit(f"asm/ holds {have or 'nothing'}: extract us first (the names are us's)")
    for obj in objs:
        out = ROOT / "src" / f"{obj}.c"
        if out.exists():
            sys.exit(f"{out.relative_to(ROOT)} exists")
        text = stub(obj)
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(text)
        print(out.relative_to(ROOT))


if __name__ == "__main__":
    main()

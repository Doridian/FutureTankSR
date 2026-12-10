#!/usr/bin/env python3
"""The shifted build's linker script (docs/LAYOUT.md, "The shifted build").

    ld_shift.py <in.ld> <out.ld> <pad>

Puts <pad> bytes of zeros at the start of the image's `.rdata`, `.text` and
`.data` (so `.sdata`, `$gp`, `.sbss` and `.bss` move too).  Everything
moves but the load address; a build that still runs the same proves nothing
depends on where things are.  The objects are the matching build's.
"""
import re
import sys

src, dst, pad = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(src).read()
n = 0
for sym in ("main_RODATA_START", "main_TEXT_START", "main_DATA_START"):
    s, k = re.subn(rf"(\n(\s*){sym} = \.;\n)", rf"\1\2. += {pad};\n", s)
    n += k
assert n == 3, f"expected 3 places for the pads, found {n}"
open(dst, "w").write(s)

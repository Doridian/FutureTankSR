#!/usr/bin/env python3
"""An input script's "#poke FRAME NAME[+OFFSET] VALUE" lines as psx_run's
$PSX_RUN_POKE (FRAME:ADDR=VALUE,...), the names' addresses from the link
map (the port reads the lines itself, by the game's variables' names:
port/host/input.c).

    tools/script_pokes.py SCRIPT build/<v>/sr.<v>.map
"""
import re
import sys


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    script, mapfile = sys.argv[1:]
    pokes = []
    for n, line in enumerate(open(script), 1):
        if line.startswith("#poke"):
            m = re.match(r"#poke\s+(\d+)\s+(\w+)(?:\+(\w+))?\s+(-?\w+)\s*$", line)
            if not m:
                sys.exit(f"{script}:{n}: bad #poke (FRAME NAME[+OFFSET] VALUE)")
            pokes.append((int(m.group(1)), m.group(2), int(m.group(3) or "0", 0), int(m.group(4), 0)))
    if not pokes:
        return
    want = {p[1] for p in pokes}
    addrs = {}
    for line in open(mapfile):
        m = re.match(r"\s+0x([0-9a-f]+)\s+(\w+)\s*$", line)
        if m and m.group(2) in want:
            addrs[m.group(2)] = int(m.group(1), 16)
    missing = want - set(addrs)
    if missing:
        sys.exit(f"script_pokes.py: {sorted(missing)} not in {mapfile}")
    print(",".join(f"{f}:{addrs[name] + off:#x}={v & 0xFFFFFFFF:#x}" for f, name, off, v in pokes))


if __name__ == "__main__":
    main()

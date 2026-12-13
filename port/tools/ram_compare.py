#!/usr/bin/env python3
"""The game's variables in two RAM images compared, variable by variable
(docs/PORT.md, "References").

  ram_compare.py --gen DIR A.ram B.ram [--mask MASK] [--quiet] [--allow FILE]

A and B are 2 MiB images of the PlayStation's main RAM: the port's
--digest-at dumps (port/host/digest.c: the game's variables as the
PlayStation lays them out, little-endian, at the link's addresses) or
psx_run's (tools/src/psx_run.c, <frame>.ram: the emulator's RAM).  The
variables and their scalars come from the port's build, DIR/digest.c
(port/tools/exe_data.py's): only their bytes are compared (no padding;
of a pointer, whether it is NULL), and with --mask, only those the mask (the port's FILE.mask)
has.  Each variable that differs is listed with how many of its bytes do
and the first scalars that do; at the end, how many agree.  --allow FILE
names variables (one a line, # comments) whose differences are known and
explained: listed, not failed.  The exit status is 1 if any other
variable differs.
"""
import argparse
import re
import sys

RUN = re.compile(r'\{0x([0-9A-F]+),0x([0-9A-F]+),(\d+),(\d+)\}')
VAR = re.compile(r'\{ "(\w+)", 0x([0-9A-F]{8}), dr_\w+ \}')


def load_vars(path):
    runs = {}
    order = []
    for line in open(path):
        m = re.match(r'static const PortDigestRun dr_(\w+)\[\] = \{(.*)\};', line)
        if m:
            runs[m.group(1)] = [(int(p, 16), int(s), int(u)) for h, p, s, u in RUN.findall(m.group(2))
                                if int(s)]
            continue
        m = VAR.search(line)
        if m:
            order.append((m.group(1), int(m.group(2), 16)))
    return [(n, a, runs[n]) for n, a in order]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--gen', required=True, help="the port's build's gen/")
    ap.add_argument('a')
    ap.add_argument('b')
    ap.add_argument('--mask')
    ap.add_argument('--allow')
    ap.add_argument('--quiet', action='store_true', help='only the summary')
    args = ap.parse_args()
    a = open(args.a, 'rb').read()
    b = open(args.b, 'rb').read()
    mask = open(args.mask, 'rb').read() if args.mask else None
    allow = set()
    if args.allow:
        for line in open(args.allow):
            line = line.split('#')[0].strip()
            if line:
                allow.add(line)
    same = differ = allowed = 0
    total = bad = 0
    for name, addr, runs in load_vars(args.gen.rstrip('/') + '/digest.c'):
        base = addr & 0x1FFFFFFF
        n = nd = 0
        first = []
        for off, size, unit in runs:
            w = unit if unit in (2, 4, 8) else 4 if unit == 3 else 1
            for k in range(0, size, w):
                at = base + off + k
                if at + w > len(a) or (mask and mask[at] != 0xFF):
                    continue
                n += w
                x, y = a[at:at + w], b[at:at + w]
                if unit == 3:
                    x, y = bytes([any(x)]), bytes([any(y)])
                if x != y:
                    nd += w
                    if len(first) < 3:
                        first.append('+0x%X: %s %s' % (off + k, x[::-1].hex(), y[::-1].hex()))
        if not n:
            continue
        total += n
        if nd:
            bad += nd
            if name in allow:
                allowed += 1
            else:
                differ += 1
            if not args.quiet:
                print('%-14s %s%d of %d bytes differ: %s' % (name, '(known) ' if name in allow else '',
                                                          nd, n, '; '.join(first)))
        else:
            same += 1
    print('%d variables the same, %d differ%s (%d of %d bytes)' % (
        same, differ, ', %d known' % allowed if allow else '', bad, total))
    return 1 if differ else 0


if __name__ == '__main__':
    sys.exit(main())

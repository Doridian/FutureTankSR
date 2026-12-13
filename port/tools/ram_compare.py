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
(port/ref/ram_known.<v>.txt) names the differences that are known and
explained: listed, not failed.  Its lines are

  NAME [+OFF[:SIZE]][%STRIDE]

a variable, or only its bytes OFF to OFF+SIZE (SIZE 1 if left out), or
those of each STRIDE bytes from OFF (a field of every element of an
array); each entry with its reason in the # comment lines just above it
(an entry without one is an error).  The exit status is 1 if any other
byte differs.
"""
import argparse
import re
import sys

ENTRY = re.compile(r'^(\w+)(?:\s+\+(0x[0-9A-Fa-f]+|\d+)(?::(0x[0-9A-Fa-f]+|\d+))?)?(?:\s*%(0x[0-9A-Fa-f]+|\d+))?$')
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


def load_allow(path):
    """{name: [(off, size, stride)]} (off None: the whole variable)"""
    allow = {}
    reason = False
    for n, line in enumerate(open(path), 1):
        text = line.split('#')[0].strip()
        if not text:
            reason = reason or '#' in line
            if not line.strip():
                reason = False
            continue
        m = ENTRY.match(text)
        if not m:
            sys.exit('%s:%d: not NAME [+OFF[:SIZE]][%%STRIDE]' % (path, n))
        if not reason and '#' not in line:
            sys.exit('%s:%d: %s has no reason (# lines above it)' % (path, n, m.group(1)))
        name, off, size, stride = m.groups()
        allow.setdefault(name, []).append(
            (int(off, 0) if off else None, int(size, 0) if size else 1, int(stride, 0) if stride else 0))
    return allow


def allowed(rules, off, w):
    for o, size, stride in rules or ():
        if o is None:
            return True
        for k in range(off, off + w):
            d = k - o
            if d < 0 or (d % stride if stride else d) >= size:
                break
        else:
            return True
    return False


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
    allow = load_allow(args.allow) if args.allow else {}
    same = differ = known = 0
    total = bad = 0
    for name, addr, runs in load_vars(args.gen.rstrip('/') + '/digest.c'):
        base = addr & 0x1FFFFFFF
        n = nd = nbad = 0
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
                    nbad += 0 if allowed(allow.get(name), off + k, w) else w
                    if len(first) < 3:
                        first.append('+0x%X: %s %s' % (off + k, x[::-1].hex(), y[::-1].hex()))
        if not n:
            continue
        total += n
        if nd:
            bad += nd
            if nbad:
                differ += 1
            else:
                known += 1
            if not args.quiet:
                print('%-14s %s%d of %d bytes differ: %s' % (name, '' if nbad else '(known) ',
                                                          nd, n, '; '.join(first)))
        else:
            same += 1
    print('%d variables the same, %d differ%s (%d of %d bytes)' % (
        same, differ, ', %d known' % known if allow else '', bad, total))
    return 1 if differ else 0


if __name__ == '__main__':
    sys.exit(main())

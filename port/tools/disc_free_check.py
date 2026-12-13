#!/usr/bin/env python3
"""That the port's snapshot and its builds carry none of the disc's data
(docs/PORT.md, "The snapshot" and "The page"; after Fuse64's
rom_free_check.py).

  disc_free_check.py [--version V] [--snapshot DIR] [--page DIR]
                     [--disc] [--exe EXE] [--assets DIR] [--min N] [FILE_OR_DIR ...]

Without the disc (CI):

  --snapshot DIR   port/snapshot/<v>: symbols.txt is names, addresses and
                   sizes, nothing else; exe.json's answers are booleans,
                   addresses (every word a pointer's, NULL or inside
                   the executable's RAM) and one checksum, nothing else.
  --page DIR       the page's site (what is deployed): only the page's
                   files (index.html, futuretanksr-us and -eu's .html, .js
                   and .wasm; no emscripten package of preloaded files), no
                   file of the disc's names, and none larger than the
                   page's module could be.

With the disc (--disc, the extract's assets/disc/files, or --exe and
--assets): every FILE (or every file under DIR, the snapshot and a build
directory's outputs alike) is scanned whole for runs of the disc's bytes:
the executable's data the port leaves out (the runs the snapshot's
exe.json says the host fills from the player's disc) and every other file
of the data track.  A run counts at --min bytes (32) with 6 or more
distinct byte values in it and not a progression (zeros, fills, counting
tables as a font's don't).  The game's C (src/) and its own data are compiled in, as in the
repository; those are not the bytes looked for.  Exits 1 on any run.
"""
import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
EXE_NAMES = {'us': 'SCUS_949.02', 'eu': 'SCES_010.23'}
MIN_DISTINCT = 6
# the executable's RAM: where a pointer's word may point (kernel's RAM to the
# end of the 2 MB)
RAM = (0x80000000, 0x80200000)
# the page's module is about 2 MB; a disc's file is far larger
PAGE_MAX = 32 << 20
PAGE_FILES = re.compile(r'^(index\.html|futuretanksr-(us|eu)\.(html|js|wasm))$')

problems = []


def problem(msg):
    problems.append(msg)
    if len(problems) <= 40:
        print('disc_free_check.py: ' + msg)
    elif len(problems) == 41:
        print('disc_free_check.py: (more)')


def check_snapshot(d, v):
    sym = os.path.join(d, 'symbols.txt')
    line_re = re.compile(r'^[0-9a-f]{8} [0-9a-f]{8} [TD] [A-Za-z_]\w*$')
    n = 0
    for i, line in enumerate(open(sym).read().splitlines()):
        if line.startswith('#'):
            continue
        n += 1
        if not line_re.match(line):
            problem('%s:%d: not an address, a size and a name: %r' % (sym, i + 1, line[:60]))
    facts = json.load(open(os.path.join(d, 'exe.json')))
    extra = set(facts) - {'about', 'version', 'nonzero', 'words', 'fill'}
    if extra:
        problem('%s/exe.json: unknown keys %s' % (d, sorted(extra)))
    if facts.get('version') != v:
        problem('%s/exe.json: not %s\'s' % (d, v))
    key_re = re.compile(r'^[0-9A-F]+\+[0-9A-F]+$')
    for k, val in facts['nonzero'].items():
        if not key_re.match(k) or val not in (0, 1):
            problem('%s/exe.json: nonzero %r: %r is not a boolean' % (d, k, val))
    for k, val in facts['words'].items():
        if not re.match(r'^[0-9A-F]+$', k) or not re.match(r'^[0-9A-F]{8}$', val) or \
                not (int(val, 16) == 0 or RAM[0] <= int(val, 16) < RAM[1]):
            problem('%s/exe.json: word at %r: %r is neither NULL nor an address in the executable\'s RAM'
                    % (d, k, val))
    fill = facts['fill']
    if set(fill) != {'fnv', 'runs'} or not re.match(r'^[0-9A-F]{8}$', fill['fnv']) or \
            not all(isinstance(r, list) and len(r) == 2 and all(isinstance(x, int) for x in r) for r in fill['runs']):
        problem('%s/exe.json: fill is not runs and one checksum' % d)
    print('disc_free_check.py: %s: %d symbols, %d variables\' zeros, %d addresses, one checksum of %d runs '
          '(%d bytes): no data' % (os.path.relpath(d), n, len(facts['nonzero']), len(facts['words']),
                                   len(fill['runs']), sum(r[1] for r in fill['runs'])))
    return fill['runs']


def check_page(d, disc_names):
    names = []
    for base, dirs, files in os.walk(d):
        for f in files:
            p = os.path.join(base, f)
            rel = os.path.relpath(p, d)
            names.append(rel)
            if not PAGE_FILES.match(rel):
                problem('%s: %s is not one of the page\'s files' % (d, rel))
            if f.upper().split(';')[0] in disc_names:
                problem('%s: %s has a disc file\'s name' % (d, rel))
            if os.path.getsize(p) > PAGE_MAX:
                problem('%s: %s is %d bytes, more than the page could be' % (d, rel, os.path.getsize(p)))
    if not any(n.endswith('.wasm') for n in names):
        problem('%s: no .wasm: not the page' % d)
    print('disc_free_check.py: %s: %s' % (os.path.relpath(d), ', '.join(sorted(names))))


def distinct(b):
    """a window that says something: MIN_DISTINCT byte values, and not a
    progression (a table of 0, 1, 2, ... in bytes, halfwords or words, as
    a font's or any counter's: the differences at each stride take as many
    values)"""
    if len(set(b)) < MIN_DISTINCT:
        return False
    for k in (1, 2, 4):
        if len(set((b[i + k] - b[i]) & 0xFF for i in range(len(b) - k))) < MIN_DISTINCT:
            return False
    return True


def scan(targets, sources, w):
    """sources: [(what, bytes)]; every window of w bytes of the targets
    indexed, each source looked up every w/2 bytes (so that any run of
    1.5 w is found)"""
    datas = [open(p, 'rb').read() for p in targets]
    index = {}
    for t, data in enumerate(datas):
        mv = memoryview(data)
        for i in range(len(data) - w + 1):
            index.setdefault(hash(mv[i:i + w].tobytes()), (t, i))
    found = [0] * len(targets)
    step = max(1, w // 2)
    for what, src in sources:
        smv = memoryview(src)
        last = -1
        for j in range(0, len(src) - w + 1, step):
            if j < last:
                continue
            hit = index.get(hash(smv[j:j + w].tobytes()))
            if hit is None:
                continue
            t, at = hit
            data = datas[t]
            win = src[j:j + w]
            if data[at:at + w] != win or not distinct(win):
                continue
            n = w
            while j + n < len(src) and at + n < len(data) and src[j + n] == data[at + n]:
                n += 1
            last = j + n
            found[t] += n
            problem('%s+0x%X: %d bytes of %s+0x%X' % (os.path.relpath(targets[t]), at, n, what, j))
    for t, path in enumerate(targets):
        print('disc_free_check.py: %s: %d bytes scanned, %s' % (
            os.path.relpath(path), len(datas[t]),
            '%d of the disc\'s' % found[t] if found[t] else 'none of the disc\'s'))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', default='us', choices=sorted(EXE_NAMES))
    ap.add_argument('--snapshot', metavar='DIR', help='check the snapshot\'s files hold no data')
    ap.add_argument('--page', metavar='DIR', help='check the site holds only the page\'s files')
    ap.add_argument('--disc', action='store_true', help='scan for the disc\'s bytes (the extract\'s files)')
    ap.add_argument('--exe', help='the executable (default: the extract\'s)')
    ap.add_argument('--assets', help='the data track\'s files (default: the extract\'s assets/disc/files)')
    ap.add_argument('--min', type=int, default=32, help='the shortest run that counts (32)')
    ap.add_argument('paths', nargs='*', help='files or directories to scan (with --disc)')
    a = ap.parse_args()
    v = a.version
    snap = a.snapshot or os.path.join(ROOT, 'port', 'snapshot', v)
    runs = check_snapshot(snap, v) if a.snapshot else None

    assets = a.assets or os.path.join(ROOT, 'assets', 'disc', 'files')
    disc_names = set(EXE_NAMES.values()) | {'SYSTEM.CNF'}
    if os.path.isdir(assets):
        for base, dirs, files in os.walk(assets):
            disc_names |= {f.upper() for f in files}
    if a.page:
        check_page(a.page, disc_names)

    if a.disc or a.exe or a.assets:
        exe_path = a.exe or os.path.join(assets, EXE_NAMES[v])
        if not os.path.exists(exe_path):
            sys.exit('disc_free_check.py: no %s: make VERSION=%s extract first (or --exe, --assets)' % (exe_path, v))
        exe = open(exe_path, 'rb').read()
        if runs is None:
            runs = json.load(open(os.path.join(snap, 'exe.json')))['fill']['runs']
        sources = [('%s(0x%X)' % (EXE_NAMES[v], off), exe[off:off + n]) for off, n in runs]
        for base, dirs, files in os.walk(assets):
            for f in sorted(files):
                p = os.path.join(base, f)
                if os.path.abspath(p) != os.path.abspath(exe_path):
                    sources.append((os.path.relpath(p, assets), open(p, 'rb').read()))
        targets = []
        for p in a.paths:
            if os.path.isdir(p):
                for base, dirs, files in os.walk(p):
                    targets += [os.path.join(base, f) for f in sorted(files)]
            else:
                targets.append(p)
        print('disc_free_check.py: looking for %d runs of %s\'s data the port leaves out and %d of the data '
              'track\'s files (%d bytes) in %d files' % (len(runs), EXE_NAMES[v], len(sources) - len(runs),
                                                        sum(len(s) for _, s in sources), len(targets)))
        scan(targets, sources, a.min)
    elif a.paths:
        sys.exit('disc_free_check.py: scanning files needs the disc (--disc, or --exe and --assets)')

    if problems:
        sys.exit('disc_free_check.py: %d problems' % len(problems))


if __name__ == '__main__':
    main()

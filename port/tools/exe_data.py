#!/usr/bin/env python3
"""The executable's data the game's C declares and no C defines yet, for
the port (docs/PORT.md, "The executable's data").

The C still reaches about 170 variables that are the asm's (.data and
.rodata pieces of 3370 and others): on the PlayStation the link gives them
their bytes from asm/data/.  The port has no asm, and its executable
mustn't carry the game's bytes, so this writes:

- gen/tu/<object>.c for every src/<object>.c: the file itself, then a
  definition (zeros) of each such variable it is the first to declare, of
  the type the C declares (an array the C leaves without a size gets the
  PlayStation's, from the link's size and the element's size there).
- gen/exe_fill.c: where each variable's bytes are in the executable (its
  file offset and size), for those whose bytes aren't all zeros, with a
  checksum of those bytes; port/host/exefill.c copies them from the
  player's disc at startup.  A variable whose type is wider on the host
  (it holds pointers) can't be copied as bytes: the host says which.

Reads: the C (clang's AST, for the declarations; a probe compiled for the
PlayStation, for the sizes), build/<v>/sr.<v>.elf's symbols (the link's
addresses and sizes: make VERSION=<v> first) and the executable
(assets/disc/files/, make VERSION=<v> extract).
"""
import argparse
import json
import os
import re
import subprocess
import sys

T_ADDR = 0x80010000
HEADER = 0x800


def ast_decls(clang, cflags, path):
    """(name, qualType, storageClass) of every variable named D_* the file
    declares at file scope."""
    out = subprocess.run([clang] + cflags + ['-fsyntax-only', '-w', '-Xclang', '-ast-dump=json',
                                             '-Xclang', '-ast-dump-filter=D_', path],
                         check=True, capture_output=True, text=True).stdout
    dec = json.JSONDecoder()
    i = 0
    res = []
    while True:
        while i < len(out) and out[i] != '{':
            i += 1
        if i >= len(out):
            break
        obj, i = dec.raw_decode(out, i)
        if obj.get('kind') != 'VarDecl' or not obj.get('name', '').startswith('D_'):
            continue
        t = obj['type']
        if obj.get('mangledName', obj['name']).lstrip('\x01') != obj['name']:
            continue  # an asm label: another name's (game/pad.h's D_8008E6AC_48EB4)
        res.append((obj['name'], t.get('desugaredQualType', t['qualType']), obj.get('storageClass', ''),
                    obj.get('isUsed', False) or obj.get('isReferenced', False)))
    return res


def elf_symbols(nm, elf):
    syms = {}
    out = subprocess.run([nm, '-S', elf], check=True, capture_output=True, text=True).stdout
    for line in out.splitlines():
        f = line.split()
        if len(f) == 4 and not f[3].endswith('.NON_MATCHING'):
            syms[f[3]] = (int(f[0], 16), int(f[1], 16))
    return syms


def fnv1a(data, h=0x811C9DC5):
    for b in data:
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--root', required=True)
    ap.add_argument('--version', required=True)
    ap.add_argument('--gen', required=True)
    ap.add_argument('--clang', default='clang')
    ap.add_argument('--nm', default='nm')
    ap.add_argument('--exe', help="the executable (default: the extract's)")
    ap.add_argument('--port-include', required=True)
    args = ap.parse_args()

    root = os.path.abspath(args.root)
    v = args.version
    vdef = '-DVERSION_%s=1' % v.upper()
    src_dir = os.path.join(root, 'src')
    srcs = sorted(f for f in os.listdir(src_dir) if f.endswith('.c'))
    host_flags = ['-std=gnu89', '-fsigned-char', '-DTARGET_PC', '-DNON_MATCHING', vdef,
                  '-I' + os.path.join(root, 'include'), '-I' + args.port_include]
    elf = os.path.join(root, 'build', v, 'sr.%s.elf' % v)
    if not os.path.exists(elf):
        sys.exit('exe_data.py: no %s: make VERSION=%s first (the link gives where the data is)' % (elf, v))
    exe_path = args.exe or os.path.join(root, 'assets', 'disc', 'files', 'SCUS_949.02' if v == 'us' else 'SCES_010.23')
    exe = open(exe_path, 'rb').read()
    syms = elf_symbols(args.nm, elf)

    defined = set()
    declared = {}  # name -> (file, qualType)
    for f in srcs:
        for name, qt, sc, used in ast_decls(args.clang, host_flags, os.path.join(src_dir, f)):
            if sc == 'extern':
                if used:
                    declared.setdefault(name, (f, qt))
            else:
                defined.add(name)
    want = {n: d for n, d in declared.items() if n not in defined}
    missing = sorted(n for n in want if n not in syms)
    if missing:
        sys.exit('exe_data.py: declared, defined by no C and not in the link: ' + ' '.join(missing))

    # the PlayStation's element sizes, for arrays the C leaves without one,
    # and every variable's size there: a probe of each owner file, for mipsel
    by_file = {}
    for n, (f, qt) in want.items():
        by_file.setdefault(f, []).append(n)
    os.makedirs(os.path.join(args.gen, 'tu'), exist_ok=True)
    psx = {}
    for f, names in sorted(by_file.items()):
        probe = os.path.join(args.gen, 'tu', f[:-2] + '.probe.c')
        with open(probe, 'w') as o:
            o.write('#include "%s"\n' % os.path.join(src_dir, f))
            for n in sorted(names):
                qt = want[n][1]
                if qt.endswith('[]'):
                    o.write('char port_elem_%s[sizeof(%s[0])];\n' % (n, n))
                else:
                    o.write('char port_size_%s[sizeof(%s)];\n' % (n, n))
        # (the PlayStation's C, not the port's, for i386 with 8-byte values
        # 8-aligned, which lays a structure out as the PlayStation does, as
        # Fuse64's cdata.py; only the probe's declarations are read, from
        # the AST: a function's GCC-only C, 28D28's casts as lvalues, is an
        # error there and doesn't matter)
        out = subprocess.run([args.clang, '-m32', '-malign-double', '-std=gnu89', '-fsigned-char', '-DM2CTX',
                              vdef, '-nostdinc', '-I' + os.path.join(root, 'include'), '-w', '-fsyntax-only',
                              '-Xclang', '-ast-dump=json', '-Xclang', '-ast-dump-filter=port_', probe],
                             capture_output=True, text=True).stdout
        for m in re.finditer(r'"name": "port_(elem|size)_(\w+)",.*?"qualType": "char\[(\d+)\]"', out, re.S):
            psx[m.group(2)] = (m.group(1), int(m.group(3)))
        for n in names:
            if n not in psx:
                sys.exit('exe_data.py: no PlayStation size for %s (%s)' % (n, probe))

    fills = []
    for f in srcs:
        names = sorted(by_file.get(f, []), key=lambda n: syms[n][0])
        with open(os.path.join(args.gen, 'tu', f), 'w') as o:
            o.write('/* Generated by port/tools/exe_data.py: src/%s, then the executable\'s data it\n'
                    '   is the first to declare and no C defines (zeros: port/host/exefill.c fills them). */\n' % f)
            o.write('#include "%s"\n' % os.path.join(src_dir, f))
            for n in names:
                addr, size = syms[n]
                kind, s = psx[n]
                qt = want[n][1]
                if kind == 'elem':
                    count = size // s
                    o.write('__typeof__(%s[0]) %s[%d]; /* %08X, 0x%X bytes */\n' % (n, n, count, addr, size))
                    psize = count * s
                else:
                    o.write('__typeof__(%s) %s; /* %08X, 0x%X bytes */\n' % (n, n, addr, size))
                    psize = s
                off = addr - T_ADDR + HEADER
                data = exe[off:off + psize] if addr < 0x801F8A48 else b''
                if any(data):
                    fills.append((n, f, off, psize, data))
    h = 0x811C9DC5
    for n, f, off, psize, data in fills:
        h = fnv1a(data, h)
    with open(os.path.join(args.gen, 'exe_fill.c'), 'w') as o:
        o.write('/* Generated by port/tools/exe_data.py: where the executable has the bytes of the\n'
                '   variables gen/tu/ defines (docs/PORT.md, "The executable\'s data"). */\n')
        o.write('#include "exefill.h"\n\n')
        for n, f, off, psize, data in fills:
            o.write('extern char %s[];\n' % n)
        o.write('\n/* The variables\' host sizes come from gen/tu (exefill_sizes.c). */\n')
        o.write('const PortExeFill port_exe_fill[] = {\n')
        for n, f, off, psize, data in fills:
            o.write('    { "%s", %s, 0x%X, 0x%X },\n' % (n, n, off, psize))
        o.write('};\n')
        o.write('const int port_exe_fill_count = %d;\n' % len(fills))
        o.write('const unsigned port_exe_fill_fnv = 0x%08X;\n' % h)
    # each owner TU also records the host size of what it fills
    fill_names = {n for n, *_ in fills}
    for f in srcs:
        names = [n for n in by_file.get(f, []) if n in fill_names]
        if not names:
            continue
        with open(os.path.join(args.gen, 'tu', f), 'a') as o:
            for n in sorted(names, key=lambda n: syms[n][0]):
                o.write('const unsigned long port_host_size_%s = sizeof(%s);\n' % (n, n))
    with open(os.path.join(args.gen, 'exe_fill_sizes.c'), 'w') as o:
        o.write('/* Generated by port/tools/exe_data.py: the filled variables\' host sizes. */\n')
        o.write('#include "exefill.h"\n\n')
        for n, *_ in fills:
            o.write('extern const unsigned long port_host_size_%s;\n' % n)
        o.write('\nconst unsigned long *const port_exe_fill_host_size[] = {\n')
        for n, *_ in fills:
            o.write('    &port_host_size_%s,\n' % n)
        o.write('    0\n};\n')
    total = sum(p for _, _, _, p, _ in fills)
    print('exe_data.py: %d variables defined, %d with bytes to fill (%d bytes)' % (len(want), len(fills), total))


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""The executable's data the game's C reads and the asm defines, for the
port (docs/PORT.md, "The executable's data").

The C still reaches about 200 variables whose bytes are the asm's: those
it declares `extern` and no C defines (.data and .rodata pieces of 3370
and others), and those it declares as tentative definitions, which the
asm defines on the PlayStation ("Globals and $gp", docs/DECOMPILING.md).
On the PlayStation the link gives them their bytes from asm/data/.  The
port has no asm, and its executable mustn't carry the game's bytes, so
this writes:

- gen/tu/<object>.c for every src/<object>.c: the file itself, then a
  definition (zeros) of each extern variable it is the first to declare
  and no C defines, of the type the C declares (an array the C leaves
  without a size gets the PlayStation's, from the link's size and the
  element's size there).
- gen/exe_fill.c: for each such variable (and each tentative definition)
  whose bytes in the executable aren't all zeros, where they are in the
  executable's file, a checksum, and how they map onto the host's layout
  of its type: runs of bytes copied from their PlayStation offsets to
  their host ones, and pointers, each resolved here from the word in the
  executable to the symbol it points into (the link's symbols) and an
  offset, which the host turns into its own address of that symbol.
  port/host/exefill.c reads the player's disc's executable at startup and
  does that.

The host's and the PlayStation's offsets and sizes come from two probes
of each owner file: the port's C for the host (TARGET_PC), and the
PlayStation's (M2CTX) compiled for i386 with 8-byte values 8-aligned,
which lays a structure out as the PlayStation does (as Fuse64's
cdata.py does).  Only their declarations are read, from clang's AST.

Reads: the C (clang's AST), build/<v>/sr.<v>.elf's symbols (make
VERSION=<v> first) and the executable (assets/disc/files/, make
VERSION=<v> extract); or, with --snapshot DIR, in place of those two,
port/snapshot/<v>/ (docs/PORT.md, "The snapshot"): the link's symbols
(symbols.txt) and what this reads of the executable's bytes (exe.json:
which variables' bytes aren't all zeros, the words the pointers have,
the fill's checksum), never a byte of the game's.  --record DIR writes
those two files from the extract (port/tools/snapshot.py); --strict, with
--snapshot, says the snapshot is stale when it holds a fact this run
didn't ask for (the C's data changed since it was written).
"""
import argparse
import bisect
import json
import os
import re
import struct
import subprocess
import sys

T_ADDR = 0x80010000
HEADER = 0x800
BSS = None  # where .bss starts, the link's main_bss_VRAM (us 0x801F8A48): what is after is zeros

# Arrays the C declares without a size that are an array field of another
# variable, its extent (to the next symbol) running on past that field: the
# alias is of the field, the elements the code reads being only the field's.
ALIAS_FIELD = {
    # game/hud.h's D_8008EE4C.unk38[2], the map's frame's colours (4B16C and
    # 34B68 read [0] and [1])
    'D_8008EE84',
}

# Names inside another variable's data that stay objects of their own on
# the host, without a warning: what lies over them is the other's last
# element, past its data.
APART = {
    # 5DD08.h's units by player, [3][4] pointers, 0xC bytes into
    # D_800927FC[0x47]: 28D28's func_8003D178 clears 0x48 kinds where the
    # data has 0x47 and 0x24 bytes, so the last one's unk28 (NULL) lands on
    # D_8009344C[0][3], and a level's kind 0x47 would write its unk18.vz to
    # unk20 over [0][0..2].  Row 0 (units with no player) is never set
    # otherwise, so it stays NULL on both, unless a level has a kind 0x47
    # (where the PlayStation would take its coordinates for units).
    'D_8009344C',
}

# Arrays the C declares without a size whose code reaches further than the
# data the original gives them: the port defines them with this many.
HOST_COUNT = {
    # D_80103040's words (B9E8.h): func_8001C3DC takes both frames' POLY_GT4
    # pools from it, 2 * 0x258 of them, 0xF3C0 bytes of its 0x10000 on the
    # PlayStation (52 bytes each) but 0x12C00 on the host (64: the tag is a
    # pointer and a length), which would run over the next variables
    'D_801E7D08': 2 * 0x258 * 64 // 4,
}


# ---------------------------------------------------------------- the C


class Types:
    """The records and typedefs of the C (clang's JSON AST)."""

    def __init__(self):
        self.records = {}   # id -> (is_union, [(name or None, qualType, is_bitfield, anon_id)])
        self.named = {}     # 'struct X' -> id
        self.typedefs = {}  # name -> ('rec', id) or ('qt', qualType)
        self._ptr = {}

    def add_tu(self, tu):
        def record(node):
            fields = []
            last_anon = None
            for c in node.get('inner', []):
                k = c.get('kind')
                if k == 'RecordDecl':
                    if c.get('completeDefinition'):
                        record(c)
                        if not c.get('name'):
                            last_anon = c['id']
                elif k == 'FieldDecl':
                    qt = c['type']['qualType']
                    anon = None
                    if not c.get('name') and ('anonymous' in qt or 'unnamed' in qt):
                        anon = last_anon
                    elif last_anon is not None and ('(anonymous' in qt or '(unnamed' in qt) \
                            and not qt.endswith(('*', ']')):
                        self.named[qt] = last_anon  # a named field of an unnamed record type
                    fields.append((c.get('name'), qt, bool(c.get('isBitfield')), anon))
            self.records[node['id']] = (node.get('tagUsed') == 'union', fields)
            if node.get('name'):
                self.named['%s %s' % (node.get('tagUsed'), node['name'])] = node['id']

        def find_decl(node):
            if node.get('kind') == 'RecordType':
                return node['decl']['id']
            for c in node.get('inner', []):
                r = find_decl(c)
                if r:
                    return r
            return None

        for c in tu.get('inner', []):
            k = c.get('kind')
            if k == 'RecordDecl' and c.get('completeDefinition'):
                record(c)
            elif k == 'TypedefDecl' and not c.get('isImplicit'):
                rid = find_decl(c)
                if rid:
                    self.typedefs[c['name']] = ('rec', rid)
                else:
                    self.typedefs[c['name']] = ('qt', c['type']['qualType'])

    def classify(self, qt):
        """('scalar',), ('ptr',), ('array', element's qualType, n) or ('rec', id)."""
        qt = qt.strip()
        while True:
            q = re.sub(r'^(const|volatile)\s+', '', qt)
            q = re.sub(r'\s+(const|volatile)$', '', q)
            if q == qt:
                break
            qt = q
        m = re.match(r'^(.*)\(\*\[(\d+)\]\)(\(.*\))$', qt)
        if m:
            return ('array', '%s(*)%s' % (m.group(1), m.group(3)), int(m.group(2)))
        if '(*' in qt:
            return ('ptr',)
        m = re.match(r'^(.*?) ?\[(\d+)\]((?:\[\d+\])*)$', qt)
        if m:
            elem = m.group(1) + (' ' + m.group(3) if m.group(3) else '')
            return ('array', elem, int(m.group(2)))
        if qt.endswith('*'):
            return ('ptr',)
        if qt in self.named and self.records[self.named[qt]][1]:
            return ('rec', self.named[qt])
        name = re.sub(r'^(struct|union|enum)\s+', '', qt)
        if name in self.typedefs:
            kind, v = self.typedefs[name]
            if kind == 'rec':
                return ('rec', v)
            return self.classify(v)
        if qt in self.named:
            return ('rec', self.named[qt])
        return ('scalar',)

    def rec_has_ptr(self, rid):
        if rid not in self._ptr:
            self._ptr[rid] = False
            self._ptr[rid] = any(f[3] is not None and self.rec_has_ptr(f[3]) or
                                 f[3] is None and self.has_ptr(f[1]) for f in self.records[rid][1])
        return self._ptr[rid]

    def has_ptr(self, qt):
        c = self.classify(qt)
        if c[0] == 'ptr':
            return True
        if c[0] == 'array':
            return self.has_ptr(c[1])
        if c[0] == 'rec':
            return self.rec_has_ptr(c[1])
        return False


def c_path(path):
    """a path as a C string's #include takes it (Windows' backslashes would be
    escapes there)"""
    return path.replace('\\', '/')


def clang_ast(clang, flags, path):
    out = subprocess.run([clang] + flags + ['-fsyntax-only', '-w', '-Xclang', '-ast-dump=json', path],
                         capture_output=True, text=True).stdout
    return json.loads(out) if out else {'inner': []}


def var_decls(tu):
    """(name, qualType, storageClass, used, has_init) of the file-scope
    variables named D_*."""
    res = []
    for c in tu.get('inner', []):
        if c.get('kind') != 'VarDecl' or not c.get('name', '').startswith('D_'):
            continue
        # (Mach-O's names begin with an underscore: macOS)
        if c.get('mangledName', c['name']).lstrip('\x01') not in (c['name'], '_' + c['name']):
            continue  # an asm label: another name's (game/pad.h's D_8008E6AC_48EB4)
        t = c['type']
        res.append((c['name'], t['qualType'], c.get('storageClass', ''),
                    bool(c.get('isUsed') or c.get('isReferenced')), 'init' in c))
    return res


def probe_values(clang, flags, probe):
    """The sizes of the probe's port_q<k> arrays, minus one: {k: value}."""
    out = subprocess.run([clang] + flags + ['-w', '-fsyntax-only', '-Xclang', '-ast-dump=json',
                                            '-Xclang', '-ast-dump-filter=port_q', probe],
                         capture_output=True, text=True).stdout
    vals = {}
    for m in re.finditer(r'"name": "port_q(\d+)",.*?"qualType": "char\[(\d+)\]"', out, re.S):
        vals[int(m.group(1))] = int(m.group(2)) - 1
    return vals


def elf_symbols(nm, elf):
    """{name: (address, size, is_function)}"""
    out = subprocess.run([nm, '-S', elf], check=True, capture_output=True, text=True).stdout
    return parse_symbols(out)


def parse_symbols(out):
    """nm -S's lines (or the snapshot's symbols.txt, the same format with
    only what this keeps) as {name: (address, size, is_function)}"""
    syms = {}
    for line in out.splitlines():
        if line.startswith('#'):
            continue
        f = line.split()
        if len(f) == 4:
            addr, size, t, name = int(f[0], 16), int(f[1], 16), f[2], f[3]
        elif len(f) == 3:
            addr, size, t, name = int(f[0], 16), 0, f[1], f[2]
        else:
            continue
        if name == 'main_bss_VRAM':
            global BSS
            BSS = addr
        if name.endswith('.NON_MATCHING') or t in 'aAU' or not re.match(r'^[A-Za-z_]\w*$', name):
            continue
        # (the link has one section: a function is what isn't named as data)
        syms[name] = (addr, size, not re.match(r'^(D_|jtbl_)', name))
    return syms


def write_symbols(path, syms, version):
    """the snapshot's symbols.txt: the link's symbols as this keeps them,
    in nm -S's format"""
    with open(path, 'w') as o:
        o.write('# port/snapshot/%s/symbols.txt, written by port/tools/snapshot.py from\n'
                '# build/%s/sr.%s.elf: the symbols port/tools/exe_data.py keeps, as nm -S\n'
                '# gives them (address, size, T or D, name; docs/PORT.md, "The snapshot")\n'
                % (version, version, version))
        for name, (addr, size, fn) in sorted(syms.items(), key=lambda kv: (kv[1][0], kv[0])):
            o.write('%08x %08x %s %s\n' % (addr, size, 'T' if fn else 'D', name))


class Exe:
    """What this reads of the executable's bytes: whether a run is all
    zeros, a pointer's word, the checksum of the runs the host fills.
    From the executable itself (recording each answer, for --record), or
    from the snapshot's exe.json (the answers, without the bytes)."""

    def __init__(self, data=None, facts=None, version=None):
        self.data = data
        self.facts = facts
        self.version = version
        self.rec = {'nonzero': {}, 'words': {}, 'fill': None}

    def stale(self, what):
        sys.exit('exe_data.py: the snapshot (port/snapshot/%s) has no %s: the C\'s data changed since it '
                 'was written; regenerate it with the extract (make VERSION=%s port-snapshot, docs/PORT.md, '
                 '"The snapshot")' % (self.version, what, self.version))

    def nonzero(self, off, n):
        key = '%X+%X' % (off, n)
        if self.facts is None:
            v = any(self.data[off:off + n])
        elif key in self.facts['nonzero']:
            v = bool(self.facts['nonzero'][key])
        else:
            self.stale('answer for whether the 0x%X bytes at 0x%X are zeros' % (n, off))
        self.rec['nonzero'][key] = int(v)
        return v

    def word(self, off):
        key = '%X' % off
        if self.facts is None:
            v = struct.unpack_from('<I', self.data, off)[0]
        elif key in self.facts['words']:
            v = int(self.facts['words'][key], 16)
        else:
            self.stale("word at 0x%X (a pointer's)" % off)
        self.rec['words'][key] = '%08X' % v
        return v

    def fnv(self, runs):
        """FNV-1a of the runs (offset, size), one after another"""
        runs = [[off, n] for off, n in runs]
        if self.facts is None:
            h = 0x811C9DC5
            for off, n in runs:
                h = fnv1a(self.data[off:off + n], h)
        elif self.facts['fill']['runs'] == runs:
            h = int(self.facts['fill']['fnv'], 16)
        else:
            self.stale("checksum of these runs (the variables the host fills aren't the ones it was written for)")
        self.rec['fill'] = {'runs': runs, 'fnv': '%08X' % h}
        return h

    def unused(self):
        """the snapshot's facts this run didn't ask for"""
        res = ['nonzero ' + k for k in self.facts['nonzero'] if k not in self.rec['nonzero']]
        res += ['word ' + k for k in self.facts['words'] if k not in self.rec['words']]
        return res

    def write(self, path):
        def hexkey(kv):
            return [int(x, 16) for x in kv[0].split('+')]

        with open(path, 'w') as o:
            o.write('{\n "about": "port/tools/exe_data.py\'s answers from the executable\'s bytes, '
                    'none of the bytes (docs/PORT.md, \\"The snapshot\\"): nonzero, for each variable '
                    '(its offset+size in the file) whether its bytes are not all zeros; words, the word '
                    '(an address) at each offset of a pointer it resolves; fill, the runs the host fills '
                    '(offset, size) and their FNV-1a checksum",\n')
            o.write(' "version": %s,\n' % json.dumps(self.version))
            o.write(' "nonzero": {\n%s\n },\n' % ',\n'.join(
                '  "%s": %d' % kv for kv in sorted(self.rec['nonzero'].items(), key=hexkey)))
            o.write(' "words": {\n%s\n },\n' % ',\n'.join(
                '  "%s": "%s"' % kv for kv in sorted(self.rec['words'].items(), key=hexkey)))
            fill = self.rec['fill']
            o.write(' "fill": {\n  "fnv": "%s",\n  "runs": [\n%s\n  ]\n }\n}\n' % (
                fill['fnv'], ',\n'.join('   [%d, %d]' % tuple(r) for r in fill['runs'])))


def addr_of(expr):
    """an alias's address: its expression's, or the expression itself
    when it is one (a run of an array's elements, "(&X[i])")"""
    return expr if expr.startswith('(&') and expr.endswith(')') else '&' + expr


def cand_types(want, tentative):
    d = dict(want)
    d.update(tentative)
    return d


def fnv1a(data, h=0x811C9DC5):
    for b in data:
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h


# ---------------------------------------------------------------- layouts


class Plan:
    """A variable's type as a tree of expressions whose offsets and sizes
    the probes give (keys into a list of C expressions)."""

    def __init__(self, types):
        self.types = types
        self.exprs = []
        self.index = {}

    def key(self, e):
        if e not in self.index:
            self.index[e] = len(self.exprs)
            self.exprs.append(e)
        return self.index[e]

    def node(self, expr, qt):
        """(kind, size key, has_ptr, children); children of a record are
        (offset key or None for a bitfield, node), of an array (n, node)."""
        t = self.types
        c = t.classify(qt)
        size = self.key('sizeof(%s)' % expr)
        if c[0] == 'scalar':
            return ('scalar', size, False, None)
        if c[0] == 'ptr':
            return ('ptr', size, True, qt)  # (its type: what it points at, for a blob's)
        if c[0] == 'array':
            return ('array', size, t.has_ptr(qt), (c[2], self.node('%s[0]' % expr, c[1])))
        is_union, fields = t.records[c[1]]
        has = t.rec_has_ptr(c[1])
        kids = []
        self._fields(expr, fields, kids)
        if is_union and kids:
            kids = kids[:1]  # (a union holding pointers: its first member)
        # (a union holding a pointer: 'urec', its first member taken still)
        return ('urec' if is_union and has else 'rec', size, True, kids)

    def _fields(self, expr, fields, kids):
        for name, qt, bits, anon in fields:
            if anon is not None:
                # an anonymous member: its fields are the parent's
                sub = []
                self._fields(expr, self.types.records[anon][1], sub)
                if self.types.records[anon][0] and sub:
                    sub = sub[:1]
                kids.extend(sub)
            elif bits or not name:
                kids.append((None, None))
            elif name == 'pad' and self.types.classify(qt)[0] == 'scalar':
                # (libgte's SVECTOR's and VECTOR's: what the code leaves
                # there is whatever the memory held, the GTE never reads it)
                kids.append((self.key('__builtin_offsetof(__typeof__(%s), %s)' % (expr, name)),
                             ('pad', self.key('sizeof(%s.%s)' % (expr, name)), False, None)))
            else:
                kids.append((self.key('__builtin_offsetof(__typeof__(%s), %s)' % (expr, name)),
                             self.node('%s.%s' % (expr, name), qt)))


# Memory the game hands out as it likes, which holds whatever it puts
# there (structures with pointers, the disc's data in the host's order by
# its own types): not the game's state as the digest takes it
# (gen/digest.c).  A name alone: the variable; with a field: that field.
DIGEST_POOLS = {
    'D_8010304C': None,    # game/heap.h's heap (its words twice as many on the port)
    'D_801E7D08': None,    # B9E8.h's second arena's words (POLY_GT4s, their tags addresses)
    # how much of the heap things took, and where its bottom and top were:
    # structures with pointers are larger on a 64-bit host, and the heap
    # is bigger (28D28's, 49BA0's and 4B16C's heap_bottom() marks)
    'D_801F85EC': None, 'D_801F85F8': None, 'D_801F8608': None, 'D_801F8618': None,
    'D_801F861C': None, 'D_801F8620': None, 'D_801F862C': None, 'D_801F8630': None,
    'D_801F8634': None, 'D_801F8628': None,
    'D_800D82D8': 'unkAEC',      # the heap's bottom before the scripts
    'D_800D8DE8': 'unk10',       # the heap's bottom while the level is played
    # the heap's top before the background (unk64); and unk50's crect,
    # which 4B16C's func_8006032C's copy of the background's name runs into
    # past unk3C[0x14] and mode where a pointer is 4 bytes, into padding
    # where it is 8
    'D_801DF20C': ['__builtin_offsetof(UnkStruct_801DF20C, unk4.unk64)',
                   '__builtin_offsetof(UnkStruct_801DF20C, unk4.unk50.crect)'],
    'D_80103040': 'unk4',        # how much of the second arena is taken
}
# Scalars the game writes as bytes (the digest takes their bytes as they
# are, not as a value, which a big-endian host keeps the other way round)
DIGEST_BYTES = {
    # 4B16C's func_8006032C copies the background's name, more than 20
    # bytes with its ";1", into unk3C[0x14] after ReadTIM: on over unk50's mode
    'D_801DF20C': ['unk4.unk50.mode'],
}


UNIONS_SEEN = None  # a list: evaluate() adds each union holding a pointer, (psx offset, size)


def evaluate(node, hv, pv, hbase, pbase, out, problems, what):
    """The leaves of a node: ('copy', host offset, psx offset, size, unit)
    and ('ptr', host offset, psx offset).  A copy's unit is the width of
    the scalars it holds: 2, 4 or 8, or 1 for bytes, and a run of bitfields
    of 2 or 4 bytes, the word they are in (what a big-endian host swaps,
    port/host/exefill.c), 0 for padding (copied too, as bytes, but not the
    game's state: port/host/digest.c leaves it out)."""
    kind, size, has, kids = node
    hs, ps = hv.get(size), pv.get(size)
    if hs is None or ps is None:
        problems.append('%s: no size' % what)
        return
    if not has and (kind in ('scalar', 'pad') or kind == 'rec' and not kids):
        if hs == ps:
            out.append(('copy', hbase, pbase, hs, 0 if kind == 'pad' else
                        hs if kind == 'scalar' and hs in (2, 4, 8) else 1))
        else:
            problems.append('%s: %d bytes on the host, %d on the PlayStation' % (what, hs, ps))
        return
    if kind == 'ptr':
        if ps == 4:
            out.append(('ptr', hbase, pbase, kids))
        else:
            problems.append('%s: a pointer of %d bytes' % (what, ps))
        return
    if kind == 'array':
        n, elem = kids
        ehs, eps = hv.get(elem[1]), pv.get(elem[1])
        if ehs is None or eps is None:
            problems.append('%s: no element size' % what)
            return
        if hs // ehs != ps // eps:
            problems.append('%s: %d elements on the host, %d on the PlayStation' % (what, hs // ehs, ps // eps))
            return
        for i in range(n):
            evaluate(elem, hv, pv, hbase + i * ehs, pbase + i * eps, out, problems, '%s[%d]' % (what, i))
        return
    if kind == 'urec' and UNIONS_SEEN is not None:
        UNIONS_SEEN.append((pbase, ps))
    # a record: field by field, a run of bitfields copied from the end of
    # the field before it to the start of the field after (as bytes), and
    # so is padding the two layouts share (a union: its first member, and
    # the rest as bytes)
    def bits(n):
        return n if n in (2, 4) else 1
    hend = pend = 0
    pending_bits = False
    for i, (okey, kid) in enumerate(kids):
        if okey is None:
            pending_bits = True
            continue
        ho, po = hv.get(okey), pv.get(okey)
        if ho is None or po is None:
            problems.append('%s: a field with no offset' % what)
            continue
        if pending_bits:
            if ho - hend == po - pend and ho > hend:
                out.append(('copy', hbase + hend, pbase + pend, ho - hend, bits(ho - hend)))
            else:
                problems.append('%s: bitfields laid out differently' % what)
            pending_bits = False
        elif ho > hend and ho - hend == po - pend:
            out.append(('copy', hbase + hend, pbase + pend, ho - hend, 0))
        evaluate(kid, hv, pv, hbase + ho, pbase + po, out, problems, what)
        khs, kps = hv.get(kid[1]), pv.get(kid[1])
        hend, pend = ho + (khs or 0), po + (kps or 0)
    if pending_bits:
        if hs - hend == ps - pend and hs > hend:
            out.append(('copy', hbase + hend, pbase + pend, hs - hend, bits(hs - hend)))
        else:
            problems.append('%s: bitfields laid out differently' % what)
    elif hs > hend and hs - hend == ps - pend:
        out.append(('copy', hbase + hend, pbase + pend, hs - hend, 0))


def merge(leaves):
    res = []
    for leaf in sorted(leaves, key=lambda x: x[2]):
        if res and leaf[0] == 'copy' and res[-1][0] == 'copy':
            k, h, p, s, u = res[-1]
            if h + s == leaf[1] and p + s == leaf[2] and u == leaf[4]:
                res[-1] = ('copy', h, p, s + leaf[3], u)
                continue
        res.append(leaf)
    return res


# ---------------------------------------------------------------- main


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--root', required=True)
    ap.add_argument('--version', required=True)
    ap.add_argument('--gen', required=True)
    ap.add_argument('--clang', default='clang')
    ap.add_argument('--host-target', help="the host's target triple, when it isn't clang's default")
    ap.add_argument('--host-clang', help="the clang that reads the C as the host's, when it isn't --clang "
                    "(a cross toolchain's, with the target's libc headers: port/tools/cross-zig.cmake)")
    ap.add_argument('--nm', default='nm')
    ap.add_argument('--exe', help="the executable (default: the extract's)")
    ap.add_argument('--port-include', action='append', required=True)
    ap.add_argument('--snapshot', metavar='DIR', help="the symbols and the executable's facts from the snapshot")
    ap.add_argument('--record', metavar='DIR', help="write them there (symbols.txt, exe.json), from the extract")
    ap.add_argument('--strict', action='store_true', help="--snapshot: fail when it holds facts not asked for")
    args = ap.parse_args()
    host_clang = args.host_clang or args.clang
    if args.snapshot and (args.record or args.exe):
        sys.exit('exe_data.py: --snapshot reads no extract (no --record, no --exe)')

    root = os.path.abspath(args.root)
    args.gen = os.path.abspath(args.gen)
    v = args.version
    vdef = '-DVERSION_%s=1' % v.upper()
    src_dir = os.path.join(root, 'src')
    srcs = sorted(f for f in os.listdir(src_dir) if f.endswith('.c'))
    host_flags = (['--target=' + args.host_target] if args.host_target else []) + [
        '-std=gnu89', '-fsigned-char', '-DTARGET_PC', '-DNON_MATCHING', vdef,
        '-I' + os.path.join(root, 'include')] + ['-I' + d for d in args.port_include]
    psx_flags = ['-m32', '-malign-double', '-std=gnu89', '-fsigned-char', '-DM2CTX', vdef, '-nostdinc',
                 '-I' + os.path.join(root, 'include')]
    # (the PlayStation's layouts are i386's with -malign-double whatever the
    # host: -m32 alone is armv7's on an arm64 host, Apple's clang's armv4t;
    # emcc takes no other target, and its -m32 is i386's already)
    if not os.path.basename(args.clang).startswith('emcc'):
        psx_flags = ['--target=i386-unknown-linux-gnu'] + psx_flags
    if args.snapshot:
        elf = os.path.join(args.snapshot, 'symbols.txt')
        for p in (elf, os.path.join(args.snapshot, 'exe.json')):
            if not os.path.exists(p):
                sys.exit('exe_data.py: no %s (make VERSION=%s port-snapshot writes it)' % (p, v))
        syms = parse_symbols(open(elf).read())
        exe = Exe(facts=json.load(open(os.path.join(args.snapshot, 'exe.json'))), version=v)
        if exe.facts.get('version') != v:
            sys.exit('exe_data.py: %s is not %s\'s snapshot' % (args.snapshot, v))
    else:
        elf = os.path.join(root, 'build', v, 'sr.%s.elf' % v)
        if not os.path.exists(elf):
            sys.exit('exe_data.py: no %s: make VERSION=%s first (the link gives where the data is)' % (elf, v))
        exe_path = args.exe or os.path.join(root, 'assets', 'disc', 'files',
                                            'SCUS_949.02' if v == 'us' else 'SCES_010.23')
        exe = Exe(data=open(exe_path, 'rb').read(), version=v)
        syms = elf_symbols(args.nm, elf)
    if BSS is None:
        sys.exit('exe_data.py: %s: no main_bss_VRAM (where .bss starts)' % elf)

    # the declarations, and every record and typedef
    types = Types()
    defined = set()
    all_c = set()
    file_names = {}
    tentative = {}  # name -> (file, qualType): defined by the asm on the PlayStation
    declared = {}   # name -> (file, qualType)
    decl_any = {}   # name -> (file, qualType): a declaration of every one, its definition's first
    le_wanted = set()  # port_le_var's variables (the swap tables, gen/byteorder.c)
    le_types = {}      # port_le_array's types: name -> a file that uses it
    for f in srcs:
        text = open(os.path.join(src_dir, f)).read()
        le_wanted.update(re.findall(r'\bport_le_var\(\s*&?\s*(\w+)\s*\)', text))
        for t in re.findall(r'\bport_le_array\((?:[^()]|\([^()]*\))*?,\s*(\w+)\s*\)', text):
            le_types.setdefault(t, f)
        tu = clang_ast(host_clang, host_flags, os.path.join(src_dir, f))
        types.add_tu(tu)
        file_names[f] = set()
        for name, qt, sc, used, init in var_decls(tu):
            all_c.add(name)
            file_names[f].add(name)
            if sc != 'extern' or not qt.endswith('[]'):
                if sc != 'extern':
                    decl_any[name] = (f, qt)
                else:
                    decl_any.setdefault(name, (f, qt))
            if sc == 'extern':
                if used:
                    declared.setdefault(name, (f, qt))
            else:
                defined.add(name)
                if sc == '' and not init and name in syms:
                    tentative.setdefault(name, (f, qt))
    want = {n: d for n, d in declared.items() if n not in defined}
    missing = sorted(n for n in want if n not in syms)
    if missing:
        sys.exit('exe_data.py: declared, defined by no C and not in the link: ' + ' '.join(missing))

    # how far each variable's data goes: to the next variable the C
    # declares (the link's labels split the data where the asm reaches in)
    c_addrs = sorted(syms[n][0] for n in all_c if n in syms)

    def extent(n):
        a = syms[n][0]
        i = bisect.bisect_right(c_addrs, a)
        nxt = c_addrs[i] if i < len(c_addrs) else BSS
        return max(syms[n][1], nxt - a)

    # the extern ones' definitions (an array without a size: as many of
    # the PlayStation's elements, from a probe, as fit its extent)
    by_file = {}
    for n, (f, qt) in want.items():
        by_file.setdefault(f, []).append(n)
    os.makedirs(os.path.join(args.gen, 'tu'), exist_ok=True)
    for f in srcs:
        names = sorted(by_file.get(f, []), key=lambda n: syms[n][0])
        elems = {}
        unsized = [n for n in names if want[n][1].endswith('[]')]
        if unsized:
            probe = os.path.join(args.gen, 'tu', f[:-2] + '.elem.c')
            with open(probe, 'w') as o:
                o.write('#include "%s"\n' % c_path(os.path.join(src_dir, f)))
                for i, n in enumerate(unsized):
                    o.write('char port_q%d[sizeof(%s[0]) + 1];\n' % (i, n))
            vals = probe_values(args.clang, psx_flags, probe)
            for i, n in enumerate(unsized):
                if i not in vals:
                    sys.exit('exe_data.py: no PlayStation element size for %s (%s)' % (n, probe))
                elems[n] = vals[i]
        with open(os.path.join(args.gen, 'tu', f), 'w') as o:
            o.write('/* Generated by port/tools/exe_data.py: src/%s, then the executable\'s data it\n'
                    '   is the first to declare and no C defines (zeros: port/host/exefill.c fills them). */\n' % f)
            o.write('#include "%s"\n' % c_path(os.path.join(src_dir, f)))
            for n in names:
                addr, size, _ = syms[n]
                if n in elems:
                    count = HOST_COUNT.get(n, (extent(n) + elems[n] - 1) // elems[n])
                    want[n] = (want[n][0], want[n][1][:-2] + '[%d]' % count)
                    o.write('__typeof__(%s[0]) %s[%d]; /* %08X, 0x%X bytes */\n' % (n, n, count, addr, extent(n)))
                else:
                    o.write('__typeof__(%s) %s; /* %08X, 0x%X bytes */\n' % (n, n, addr, size))

    # A variable the C declares (extern) inside another's PlayStation
    # extent is that one's part on the PlayStation (display.h's D_8008E5C0
    # is D_80085CE8.unk88D8): on the host it must be the same memory too.
    # gen/port_aliases.h, included before every file of the game, makes
    # the name a pointer's target, `#define S (*port_alias_S)` (so the C's
    # `extern T S;` declares `extern T (*port_alias_S);`), and the pointer
    # is defined as the other's part's address, found by its PlayStation
    # offset.  An alias that isn't one part (it spans several) stays an
    # object of its own, with a warning.
    owner_names = {}
    for n, (f, qt) in list(want.items()) + list(tentative.items()):
        owner_names.setdefault(f, []).append(n)
    psx_sizes = {}
    for f, names in sorted(owner_names.items()):
        probe = os.path.join(args.gen, 'tu', f[:-2] + '.size.c')
        with open(probe, 'w') as o:
            o.write('#include "%s"\n' % c_path(os.path.join(args.gen, 'tu', f)))
            for i, n in enumerate(names):
                o.write('char port_q%d[sizeof(%s) + 1];\n' % (i, n))
        vals = probe_values(args.clang, psx_flags, probe)
        for i, n in enumerate(names):
            if i in vals:
                psx_sizes[n] = vals[i]
    # (an alias's own size: from a file that declares it)
    for n in want:
        if n not in psx_sizes:
            f = want[n][0]
            probe = os.path.join(args.gen, 'tu', f[:-2] + '.size.c')
            with open(probe, 'w') as o:
                o.write('#include "%s"\n' % c_path(os.path.join(args.gen, 'tu', f)))
                o.write('char port_q0[sizeof(%s) + 1];\n' % n)
            psx_sizes[n] = probe_values(args.clang, psx_flags, probe).get(0)
    # (HOST_COUNT's arrays are longer on the host only: on the PlayStation
    # they end where their data does)
    for n in HOST_COUNT:
        if psx_sizes.get(n):
            psx_sizes[n] = min(psx_sizes[n], extent(n))

    def psx_elem_size(f, n):
        probe = os.path.join(args.gen, 'tu', f[:-2] + '.size.c')
        with open(probe, 'w') as o:
            o.write('#include "%s"\n' % c_path(os.path.join(args.gen, 'tu', f)))
            o.write('char port_q0[sizeof(%s[0]) + 1];\n' % n)
        return probe_values(args.clang, psx_flags, probe).get(0)

    def fields_of(rid):
        res = []
        for name, qt, bits, anon in types.records[rid][1]:
            if anon is not None:
                res.extend(fields_of(anon))
            elif name and not bits:
                res.append((name, qt))
        return res

    def navigate(f, expr, qt, d, ssize, selem=None):
        """the expression of the part of expr at PlayStation offset d that
        is ssize bytes, or None"""
        probe = os.path.join(args.gen, 'tu', f[:-2] + '.nav.c')
        for _ in range(16):
            c = types.classify(qt)
            with open(probe, 'w') as o:
                o.write('#include "%s"\n' % c_path(os.path.join(args.gen, 'tu', f)))
                o.write('char port_q0[sizeof(%s) + 1];\n' % expr)
                if c[0] == 'array':
                    o.write('char port_q1[sizeof(%s[0]) + 1];\n' % expr)
                elif c[0] == 'rec':
                    for i, (name, fq) in enumerate(fields_of(c[1])):
                        o.write('char port_q%d[__builtin_offsetof(__typeof__(%s), %s) + 1];\n' % (2 + 2 * i, expr, name))
                        o.write('char port_q%d[sizeof(%s.%s) + 1];\n' % (3 + 2 * i, expr, name))
            vals = probe_values(args.clang, psx_flags, probe)
            size = vals.get(0)
            if size is None:
                return None
            if d == 0 and size == ssize:
                return expr
            if size < ssize or d >= size:
                return None
            if c[0] == 'array':
                es = vals.get(1)
                if not es:
                    return None
                # (an array that is a run of this one's elements, of the
                # same type: from the element it starts at)
                if selem is not None and selem == c[1] and d % es == 0 and ssize % es == 0 and d + ssize <= size:
                    return '(&%s[%d])' % (expr, d // es)  # (an address, not a part)
                expr, qt, d = '%s[%d]' % (expr, d // es), c[1], d % es
            elif c[0] == 'rec':
                for i, (name, fq) in enumerate(fields_of(c[1])):
                    fo, fs = vals.get(2 + 2 * i), vals.get(3 + 2 * i)
                    if fo is not None and fs is not None and fo <= d < fo + fs:
                        expr, qt, d = '%s.%s' % (expr, name), fq, d - fo
                        break
                else:
                    return None
            else:
                return None
        return None

    aliases = {}  # alias -> (file to define it in, expression)
    for v in sorted(psx_sizes, key=lambda n: syms[n][0]):
        if v not in cand_types(want, tentative):
            continue
        a, vsize = syms[v][0], psx_sizes[v]
        if not vsize:
            continue
        for m in sorted(all_c, key=lambda n: syms[n][0] if n in syms else 0):
            if m not in syms or m == v or not (a < syms[m][0] < a + vsize):
                continue
            where = None
            expr = None
            if m in want and psx_sizes.get(m):
                where = next((f for f in srcs if v in file_names[f] and m in file_names[f]),
                             next((f for f in srcs if v in file_names[f]), None))
                if where:
                    sc = types.classify(want[m][1])
                    expr = navigate(cand_types(want, tentative)[v][0], v, cand_types(want, tentative)[v][1], syms[m][0] - a, psx_sizes[m],
                                    sc[1] if sc[0] == 'array' else None)
                    # (ALIAS_FIELD's: the array it begins, from its first element)
                    if expr is None and sc[0] == 'array' and m in ALIAS_FIELD:
                        es = psx_elem_size(want[m][0], m)
                        if es:
                            expr = navigate(cand_types(want, tentative)[v][0], v, cand_types(want, tentative)[v][1],
                                            syms[m][0] - a, es, sc[1])
            if expr is None and m in APART:
                continue
            if expr is None:
                print('exe_data.py: warning: %s (0x%X bytes) holds %s at +0x%X: two objects on the host'
                      % (v, vsize, m, syms[m][0] - a))
            else:
                aliases[m] = (where, expr)
    # (an alias of an alias: of the first one's owner, so that the pointer's
    # initializer is a constant; defined where both names are declared)
    for m in list(aliases):
        where, expr = aliases[m]
        root = re.search(r'\w+', expr).group(0)
        while root in aliases:
            expr = expr.replace(root, aliases[root][1], 1)
            root = re.search(r'\w+', expr).group(0)
        where = next((f for f in srcs if root in file_names[f] and m in file_names[f]),
                     next((f for f in srcs if root in file_names[f]), None))
        if where is None:
            print('exe_data.py: warning: no file declares both %s and %s: two objects on the host' % (root, m))
            del aliases[m]
            continue
        aliases[m] = (where, expr)
    with open(os.path.join(args.gen, 'port_aliases.h'), 'w') as o:
        o.write('/* Generated by port/tools/exe_data.py: names the C declares for a part of\n'
                '   another variable, as that part (docs/PORT.md, "The executable\'s data"). */\n')
        for m in sorted(aliases):
            o.write('#define %s (*port_alias_%s) /* %s */\n' % (m, m, aliases[m][1]))
    for m, (where, expr) in aliases.items():
        want.pop(m, None)
    # A variable without pointers whose data goes on past its type (a
    # structure ending in an array of 1, the rest of a font's characters:
    # text.h's UnkStruct_800625A0) gets all of it: its type and the tail
    # in one object, the name an alias of it.
    tails = {n: extent(n) for n in want
             if n not in aliases and psx_sizes.get(n) and extent(n) > psx_sizes[n] and syms[n][0] < BSS
             and not want[n][1].endswith(']') and not types.has_ptr(want[n][1])}
    # the gen TUs again: without the aliases' definitions, with their pointers
    for f in srcs:
        path = os.path.join(args.gen, 'tu', f)
        lines = [l for l in open(path).read().splitlines(True)
                 if not any(l.startswith('__typeof__(%s) %s' % (m, m)) or l.startswith('__typeof__(%s[0]) %s[' % (m, m))
                            for m in list(aliases) + list(tails))]
        for m in sorted(tails):
            if want[m][0] == f:
                # (Mach-O has no aliases: there the object takes the
                # name's symbol, by an asm label)
                lines.append('#ifdef __APPLE__\n'
                             'struct { __typeof__(%s) v; char tail[0x%X]; } port_store_%s __asm__(ASM_NAME("%s"));\n'
                             '#else\n'
                             'static struct { __typeof__(%s) v; char tail[0x%X]; } port_store_%s;\n'
                             'extern __typeof__(%s) %s __attribute__((alias("port_store_%s")));\n'
                             '#endif\n'
                             '/* %08X, 0x%X bytes */\n'
                             % (m, tails[m] - psx_sizes[m], m, m,
                                m, tails[m] - psx_sizes[m], m, m, m, m, syms[m][0], tails[m]))
        for m in sorted(aliases):
            if aliases[m][0] == f and m not in file_names[f]:
                # (a file that doesn't declare the alias: the pointer as a
                # void *, the same representation as the others' T *)
                lines.append('#ifdef PORT_ALIASES\nvoid *port_alias_%s = (void *) %s;\n#endif\n' % (m, addr_of(aliases[m][1])))
            elif aliases[m][0] == f:
                lines.append('#ifdef PORT_ALIASES\n__typeof__(port_alias_%s) port_alias_%s = (__typeof__(port_alias_%s)) %s;\n'
                             '#endif\n' % (m, m, m, addr_of(aliases[m][1])))
                # the name's type must be its part's: the host lays the two
                # out by their own types (the alias of an array, its elements')
                if aliases[m][1].startswith('(&'):
                    mine, part = '(*port_alias_%s)[0]' % m, '*%s' % aliases[m][1]
                else:
                    mine, part = '*port_alias_%s' % m, aliases[m][1]
                lines.append('_Static_assert(__builtin_types_compatible_p(__typeof__(%s), __typeof__(%s)), '
                             '"%s is not of the type of its part %s");\n' % (mine, part, m, aliases[m][1]))
        open(path, 'w').write(''.join(lines))
    by_file = {}
    for n, (f, qt) in want.items():
        by_file.setdefault(f, []).append(n)

    # what to fill: those whose bytes in the executable aren't zeros (an
    # alias's are its owner's)
    cand = dict(want)
    cand.update(tentative)
    fill = {}
    for n, (f, qt) in cand.items():
        addr, size, _ = syms[n]
        off = addr - T_ADDR + HEADER
        if addr < BSS and exe.nonzero(off, extent(n)):
            fill[n] = (f, qt)

    # their layouts on both sides
    leaves = {}
    problems = {}
    owners = {}
    for n, (f, qt) in fill.items():
        owners.setdefault(f, []).append(n)
    psx_size = {}
    for f, names in sorted(owners.items()):
        plan = Plan(types)
        roots = {}
        for n in names:
            roots[n] = plan.node(n, fill[n][1])
        probe = os.path.join(args.gen, 'tu', f[:-2] + '.probe.c')
        with open(probe, 'w') as o:
            o.write('#include "%s"\n' % c_path(os.path.join(args.gen, 'tu', f)))
            for i, e in enumerate(plan.exprs):
                o.write('char port_q%d[(%s) + 1];\n' % (i, e))
        hv = probe_values(host_clang, host_flags, probe)
        pv = probe_values(args.clang, psx_flags, probe)
        for n in names:
            out, prob = [], []
            evaluate(roots[n], hv, pv, 0, 0, out, prob, n)
            leaves[n] = merge(out)
            problems[n] = prob
            psx_size[n] = pv.get(roots[n][1])
            if psx_size[n] is None:
                sys.exit('exe_data.py: no PlayStation size for %s (%s)' % (n, probe))

    # the variables the C puts in the host's byte order as they arrive from
    # the disc (port_le_var): their scalars' runs in the host's layout
    le_runs = {}
    le_owners = {}
    le_exprs = {}  # what the probe names: the variable, or a type's object
    le_qts = {}
    for n in sorted(le_wanted):
        if n not in decl_any:
            sys.exit('exe_data.py: port_le_var(%s): no declaration of it' % n)
        le_owners.setdefault(decl_any[n][0], []).append(n)
        le_exprs[n], le_qts[n] = n, decl_any[n][1]
    for t, f in sorted(le_types.items()):
        key = 'type ' + t
        le_owners.setdefault(f, []).append(key)
        le_exprs[key], le_qts[key] = '(*(%s *) 0)' % t, t
    for f, names in sorted(le_owners.items()):
        plan = Plan(types)
        roots = {n: plan.node(le_exprs[n], le_qts[n]) for n in names}
        probe = os.path.join(args.gen, 'tu', f[:-2] + '.le.c')
        with open(probe, 'w') as o:
            o.write('#include "%s"\n' % c_path(os.path.join(args.gen, 'tu', f)))
            for i, e in enumerate(plan.exprs):
                o.write('char port_q%d[(%s) + 1];\n' % (i, e))
        hv = probe_values(host_clang, host_flags, probe)
        for n in names:
            out, prob = [], []
            evaluate(roots[n], hv, hv, 0, 0, out, prob, n)
            if prob or any(l[0] != 'copy' for l in out):
                sys.exit('exe_data.py: port_le_var/port_le_array(%s): %s' % (n, '; '.join(prob) or 'it holds pointers'))
            le_runs[n] = [(h, size, u) for k, h, p_, size, u in merge(out) if u > 1]
    with open(os.path.join(args.gen, 'byteorder.c'), 'w') as o:
        o.write('/* Generated by port/tools/exe_data.py: the scalars of each variable the game\'s C\n'
                '   puts in the host\'s byte order as it arrives from the disc (port_le_var:\n'
                '   port/host/byteorder.c), runs of them in the host\'s layout. */\n'
                '#include "byteorder.h"\n\n')
        var_runs = sorted(n for n in le_runs if not n.startswith('type '))
        for n in var_runs:
            if n in aliases:
                o.write('extern char *port_alias_%s;\n' % n)
            else:
                o.write('extern char %s[];\n' % n)
        for n in sorted(le_runs):
            if n.startswith('type '):
                o.write('/* port_le_array\'s %s */\nconst PortLeRun port_le_type_%s[] = {\n' % (n[5:], n[5:]))
            else:
                o.write('static const PortLeRun le_%s[] = {\n' % n)
            for h, size, u in le_runs[n]:
                o.write('    { 0x%X, %d, %d },\n' % (h, size // u, u))
            o.write('    { 0, 0, 0 }\n};\n')
        o.write('\nconst PortLeVar port_le_vars[] = {\n')
        for n in var_runs:
            o.write('    { "%s", %s, %s, le_%s },\n' % (n, '0' if n in aliases else n,
                                                    ('(char **) &port_alias_' + n) if n in aliases else '0', n))
        o.write('    { 0, 0, 0, 0 }\n};\n')

    # the game's state as the PlayStation lays it out (gen/digest.c, for
    # port/host/digest.c: --digest-log, the committed references, the
    # emulator's RAM compared): every variable the C defines and every one
    # of the asm's it reads, each with the link's address, its scalars'
    # runs (no pointers, no padding)
    dig_vars = {}
    for n in sorted(defined | set(want)):
        if n in syms and n not in aliases and n in decl_any and DIGEST_POOLS.get(n, '') is not None:
            dig_vars[n] = want[n] if n in want else decl_any[n]
    dig_leaves = {}
    dig_skipped = []
    dig_owners = {}
    for n, (f, qt) in dig_vars.items():
        dig_owners.setdefault(f, []).append(n)
    for f, names in sorted(dig_owners.items()):
        plan = Plan(types)
        roots = {n: plan.node(n, dig_vars[n][1]) for n in names}
        # (a field's name: the field; a list: those offsets' scalars)
        pool_keys = {n: [(plan.key('__builtin_offsetof(__typeof__(%s), %s)' % (n, DIGEST_POOLS[n])),
                          plan.key('sizeof(%s.%s)' % (n, DIGEST_POOLS[n])))]
                     if isinstance(DIGEST_POOLS[n], str) else [(plan.key(e), None) for e in DIGEST_POOLS[n]]
                     for n in names if DIGEST_POOLS.get(n)}
        bytes_keys = {n: [plan.key('__builtin_offsetof(__typeof__(%s), %s)' % (n, fld)) for fld in DIGEST_BYTES[n]]
                      for n in names if n in DIGEST_BYTES}
        probe = os.path.join(args.gen, 'tu', f[:-2] + '.digest.c')
        with open(probe, 'w') as o:
            o.write('#include "%s"\n' % c_path(os.path.join(args.gen, 'tu', f)))
            for i, e in enumerate(plan.exprs):
                o.write('char port_q%d[(%s) + 1];\n' % (i, e))
        hv = probe_values(host_clang, host_flags, probe)
        pv = probe_values(args.clang, psx_flags, probe)
        for n in names:
            out, prob = [], []
            global UNIONS_SEEN
            UNIONS_SEEN = []
            evaluate(roots[n], hv, pv, 0, 0, out, prob, n)
            unions, UNIONS_SEEN = UNIONS_SEEN, None
            if prob:
                dig_skipped.append('%s (%s)' % (n, prob[0]))
                continue
            # a union that holds a pointer may hold it where its first member,
            # a number, is: left out
            out = [l for l in out if not any(lo <= l[2] < lo + size for lo, size in unions)]
            for lo_key, size_key in pool_keys.get(n, []):
                lo = pv[lo_key]
                size = pv[size_key] if size_key is not None else 1
                out = [l for l in out if not lo <= l[2] < lo + size]
            if n in bytes_keys:
                at = set(pv[k] for k in bytes_keys[n])
                out = [l[:4] + (1,) if l[0] == 'copy' and l[2] in at else l for l in out]
            dig_leaves[n] = [l if l[0] == 'copy' else ('copy', l[1], l[2], 4, 3)
                             for l in merge(out) if l[0] == 'ptr' or l[4] != 0]
    with open(os.path.join(args.gen, 'digest.c'), 'w') as o:
        o.write('/* Generated by port/tools/exe_data.py: the game\'s variables as the PlayStation\n'
                '   lays them out, for port/host/digest.c: each one\'s address in the link and\n'
                '   its scalars\' runs (host offset, PlayStation offset, bytes, width: 3 for a\n'
                '   pointer, of which only whether it is NULL), no padding.  Left out, laid out\n'
                '   differently on the host:\n')
        for x in dig_skipped:
            o.write('     %s\n' % x)
        o.write('*/\n#include "digest.h"\n\n')
        for n in sorted(dig_leaves):
            o.write('static const PortDigestRun dr_%s[] = {' % n)
            for k, h, p_, size, u in dig_leaves[n]:
                o.write('{0x%X,0x%X,%d,%d},' % (h, p_, size, u))
            o.write('{0,0,0,0}};\n')
        o.write('\nconst PortDigestVar port_digest_vars[] = {\n')
        for n in sorted(dig_leaves):
            o.write('    { "%s", 0x%08X, dr_%s },\n' % (n, syms[n][0], n))
        o.write('    { 0, 0, 0 }\n};\n')

    # each pointer: the symbol its word points into, and the offset there
    # (of the symbols at one address, a name the C knows last, so it is the
    # one found: eu's link also has its own names, "D_801F8E84_eu", for us's)
    by_addr = sorted((a, n in all_c, s, n) for n, (a, s, fn) in syms.items())
    addrs = [a for a, c, s, n in by_addr]
    targets = []
    target_index = {}
    unresolved = 0

    c_vars = set(declared) | defined
    blobs = {}  # name -> (exe offset or None, size): data the C doesn't know, copied as bytes

    def host_delta(name, delta):
        if not syms[name][2] and name not in c_vars:
            a, s, _ = syms[name]
            blobs[name] = max(s, delta + 1)
            return delta
        if delta == 0:
            return 0
        if name in leaves:
            for leaf in leaves[name]:
                if leaf[0] == 'copy' and leaf[2] <= delta < leaf[2] + leaf[3]:
                    return leaf[1] + delta - leaf[2]
            return None
        qt = (cand.get(name) or declared.get(name) or (None, None))[1]
        if qt is not None and types.has_ptr(qt):
            return None
        return delta  # (a type without pointers: the same layout)

    tables = []
    blob_types = {}  # blob -> (file, type): what the first pointer to its start points at
    for n in sorted(fill, key=lambda n: syms[n][0]):
        addr, size, _ = syms[n]
        off = addr - T_ADDR + HEADER
        psize = min(psx_size[n], extent(n))
        rows = []
        if n in tails:
            psize = tails[n]
            leaves[n] = [('copy', 0, 0, psize, 1)]
        for leaf in leaves[n]:
            if leaf[0] == 'copy':
                if leaf[2] + leaf[3] <= psize:
                    rows.append((leaf[1], leaf[2], leaf[3], -1, 0, '', leaf[4]))
                continue
            if leaf[2] + 4 > psize:
                continue
            w = exe.word(off + leaf[2])
            if w == 0:
                continue
            i = bisect.bisect_right(addrs, w) - 1
            tgt = None
            while i >= 0:
                a, _, s, name = by_addr[i]
                if a == w or a <= w < a + s:
                    tgt = name
                    break
                if a < w - 0x100000:
                    break
                i -= 1
            hd = host_delta(tgt, w - syms[tgt][0]) if tgt else None
            if hd is None:
                unresolved += 1
                rows.append((leaf[1], leaf[2], 4, -2, w,
                             '%s+0x%X' % (tgt, w - syms[tgt][0]) if tgt else '0x%08X' % w, 0))
                continue
            if tgt in blobs and tgt not in blob_types and w == syms[tgt][0] and leaf[3]:
                pointee = leaf[3].strip()
                if pointee.endswith('*') and not pointee.rstrip('*').strip().endswith(')'):
                    blob_types[tgt] = (fill[n][0], pointee[:-1].strip())
            if tgt not in target_index:
                target_index[tgt] = len(targets)
                targets.append(tgt)
            rows.append((leaf[1], leaf[2], 4, target_index[tgt], hd, '', 0))
        tables.append((n, off, psize, rows, problems[n]))

    # a blob a pointer points at the start of: copied as bytes still, but
    # as an array of what the pointer's type says, its scalars' widths
    # (what a big-endian host swaps), if that type has no pointers
    blob_rows = {}
    by_owner = {}
    for t, (f, pointee) in blob_types.items():
        by_owner.setdefault(f, []).append(t)
    for f, names in sorted(by_owner.items()):
        plan = Plan(types)
        roots = {}
        for t in names:
            try:
                roots[t] = plan.node('(*(%s *) 0)' % blob_types[t][1], blob_types[t][1])
            except (KeyError, ValueError, IndexError):
                pass
        if not roots:
            continue
        probe = os.path.join(args.gen, 'tu', f[:-2] + '.blob.c')
        with open(probe, 'w') as o:
            o.write('#include "%s"\n' % c_path(os.path.join(args.gen, 'tu', f)))
            for i, e in enumerate(plan.exprs):
                o.write('char port_q%d[(%s) + 1];\n' % (i, e))
        pv = probe_values(args.clang, psx_flags, probe)
        for t, root in roots.items():
            out, prob = [], []
            evaluate(root, pv, pv, 0, 0, out, prob, t)
            es = pv.get(root[1])
            if prob or not es or any(l[0] != 'copy' for l in out):
                continue
            blob_rows[t] = (es, merge(out))
    for t in sorted(blobs, key=lambda t: syms[t][0]):
        a = syms[t][0]
        n = min(blobs[t], max(0, BSS - a))
        if n:
            rows = [(0, 0, n, -1, 0, '', 1)]
            if t in blob_rows:
                es, lv = blob_rows[t]
                rows = [(i * es + l[1], i * es + l[1], l[3], -1, 0, '', l[4] or 1)
                        for i in range(n // es) for l in lv]
                if n % es:
                    rows.append((n - n % es, n - n % es, n % es, -1, 0, '', 1))
            tables.append((t, a - T_ADDR + HEADER, n, rows, []))
    h = exe.fnv([(off, psize) for n, off, psize, rows, prob in tables])
    with open(os.path.join(args.gen, 'exe_fill.c'), 'w') as o:
        o.write('/* Generated by port/tools/exe_data.py: where the executable has the bytes of the\n'
                '   variables the asm defines and the C reads, and how they map onto the host\'s\n'
                '   layout (docs/PORT.md, "The executable\'s data"). */\n')
        o.write('#include "exefill.h"\n\n')
        for n, *_ in tables:
            if n not in blobs:
                o.write('extern char %s[];\n' % n)
        o.write('\n/* data the C doesn\'t declare that pointers point into: its bytes, as they\n'
                '   are (gen/exe_fill.c\'s port_exe_fill copies them) */\n')
        for t in sorted(blobs):
            o.write('static char %s[0x%X];\n' % (t, blobs[t]))
        o.write('\n/* what pointers point into (weak: NULL when the port has no such symbol) */\n')
        for t in targets:
            if t in blobs:
                continue
            if t in aliases:
                o.write('extern char *port_alias_%s; /* a part of another (port_aliases.h) */\n' % t)
            elif syms[t][2]:
                o.write('extern void %s(void) __attribute__((weak));\n' % t)
            else:
                o.write('extern char %s[] __attribute__((weak));\n' % t)
        o.write('\nvoid *port_exe_targets[%d];\n\nvoid port_exe_targets_init(void) {\n' % (len(targets) + 1))
        for i, t in enumerate(targets):
            o.write('    port_exe_targets[%d] = (void *) %s%s;\n' % (i, 'port_alias_' if t in aliases else '', t))
        o.write('}\n\nconst char *const port_exe_target_names[] = {\n')
        for t in targets:
            o.write('    "%s",\n' % t)
        o.write('    0\n};\n\n')
        for n, off, psize, rows, prob in tables:
            for p in prob:
                o.write('/* %s */\n' % p)
            o.write('static const PortExeLeaf leaves_%s[] = {\n' % n)
            for ho, po, s, t, d, why, u in rows:
                o.write('    { 0x%X, 0x%X, %d, %d, %d, %d },%s\n' % (ho, po, s, t, d, u,
                                                                  (' /* %s */' % why) if why else ''))
            if not rows:
                o.write('    { 0, 0, 0, -1, 0, 1 },\n')
            o.write('};\n')
        o.write('\nconst PortExeFill port_exe_fill[] = {\n')
        for n, off, psize, rows, prob in tables:
            o.write('    { "%s", %s, 0x%X, 0x%X, leaves_%s, %d, %d },\n' % (n, n, off, psize, n, len(rows), len(prob)))
        o.write('};\n')
        o.write('const int port_exe_fill_count = %d;\n' % len(tables))
        o.write('const unsigned port_exe_fill_fnv = 0x%08X;\n' % h)
    total = sum(t[2] for t in tables)
    nprob = sum(1 for t in tables if t[4])
    print('exe_data.py: %d variables defined, %d filled (%d bytes, %d of them tentative definitions), '
          '%d pointers resolved, %d not, %d variables not wholly converted'
          % (len(want), len(tables), total, sum(1 for t in tables if t[0] in tentative),
             sum(1 for t in tables for r in t[3] if r[3] >= 0), unresolved, nprob))
    if args.record:
        os.makedirs(args.record, exist_ok=True)
        write_symbols(os.path.join(args.record, 'symbols.txt'), syms, args.version)
        exe.write(os.path.join(args.record, 'exe.json'))
    if args.snapshot and args.strict:
        extra = exe.unused()
        if extra:
            sys.exit('exe_data.py: the snapshot (port/snapshot/%s) has %d facts this C doesn\'t ask for (%s): '
                     'the C\'s data changed since it was written; regenerate it with the extract (make '
                     'VERSION=%s port-snapshot)' % (args.version, len(extra), ', '.join(extra[:5]), args.version))


if __name__ == '__main__':
    main()

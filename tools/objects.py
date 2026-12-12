#!/usr/bin/env python3
"""The executable's objects (translation units), from the evidence in its code.

    objects.py              write objects.us.txt and objects.eu.txt
    objects.py --check      fail if they differ from what the executables give
    objects.py --explain    us's glue and cuts from .rdata and the statics,
                            and its objects

Reads both executables (assets/disc/files/ if extracted, else the disc
images in disc/<v>/) and lib_objects.<v>.txt if it is there.  us's objects
come from the evidence (Evidence, cut_text, cut_section), eu's are us's
mapped through the two versions' aligned functions (map_objects).
tools/layout.py turns objects.<v>.txt into splat's subsegments;
docs/LAYOUT.md ("Objects") has the rules this follows.  The lists are
generated and committed: change this, not them.
"""

import bisect
import collections
import difflib
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402

ROOT = layout.ROOT
VERSIONS = ("us", "eu")
JR_RA = 0x03E00008
# addiu, addi, loads, stores, lwc2/swc2: rs + a signed 16-bit offset
LO_OPS = {0x08, 0x09, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x32, 0x3A}
LOADS = {0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26}
BRANCHES = {0x04, 0x05, 0x06, 0x07, 0x14, 0x15, 0x16, 0x17}


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


def out_path(v):
    return os.path.join(ROOT, f"objects.{v}.txt")


def lib_path(v):
    return os.path.join(ROOT, f"lib_objects.{v}.txt")


# ---------------------------------------------------------------------------
# The image

class Image:
    """One version's executable: its words, sections, functions and what
    each function refers to."""

    def __init__(self, v):
        self.v = v
        data = layout.exe_bytes(v)
        a = self.a = layout.analyse(v, data)
        img = data[0x800:]
        self.W = struct.unpack(f"<{len(img) // 4}I", img)
        self.base = a["t_addr"]
        self.text, self.text_end = a["text"], a["text_end"]
        self.gp = a["gp"]
        self.data_in_text = set()
        for x in a["data_in_text"]:
            self.data_in_text |= {x, x + 4}
        # a library object starts a function (our finder misses some: a
        # function that ends without `jr ra`, say)
        self.libs = read_lib_objects(v)
        self.funcs = sorted(set(self._functions()) | {
            lo.start for lo in self.libs if self.text <= lo.start < self.text_end})
        self._refs = [self._scan(k) for k in range(len(self.funcs))]

    def w(self, x):
        return self.W[(x - self.base) // 4]

    def off(self, x):
        """The image offset (splat's) of an address in the image."""
        return x - self.base + 0x800

    def sect(self, x):
        a = self.a
        if self.base <= x < a["text"]:
            return "rdata"
        if a["text"] <= x < a["text_end"]:
            return "text"
        if a["text_end"] <= x < a["sdata"]:
            return "data"
        if a["sdata"] <= x < a["bss_start"]:
            return "sdata"
        if a["bss_start"] <= x < a["bss_end"]:
            return "bss"
        return None

    def code(self):
        for x in range(self.text, self.text_end, 4):
            if x not in self.data_in_text:
                yield x, self.w(x)

    def _functions(self):
        """Function starts: the entry, every jal target, and the word after
        every return's delay slot (past any zero padding) that no branch or
        jump crosses."""
        starts, jals, spans = {self.text}, set(), []
        for x, i in self.code():
            op = i >> 26
            if op in (2, 3):
                t = (x & 0xF0000000) | ((i & 0x3FFFFFF) << 2)
                if op == 3:
                    jals.add(t)
                else:
                    spans.append((x, t))
            elif op in BRANCHES or (op == 1 and (i >> 16) & 31 in (0, 1, 16, 17)):
                spans.append((x, x + 4 + 4 * s16(i & 0xFFFF)))
            elif i == JR_RA:
                starts.add(x + 8)
        starts |= {t for t in jals if self.text <= t < self.text_end}
        out = set()
        for x in starts:
            while x < self.text_end and (self.w(x) == 0 or x in self.data_in_text):
                x += 4
            if x < self.text_end:
                out.add(x)
        out = sorted(out)
        crossed = set()
        for f, t in spans:
            lo, hi = min(f, t), max(f, t)
            k = bisect.bisect_right(out, lo)
            while k < len(out) and out[k] <= hi:
                crossed.add(out[k])
                k += 1
        return [x for x in out if x not in crossed or x in jals or x == self.text]

    def fend(self, k):
        return self.funcs[k + 1] if k + 1 < len(self.funcs) else self.text_end

    def findex(self, x):
        """The function an address in .text is in."""
        return bisect.bisect_right(self.funcs, x) - 1

    def _scan(self, k):
        """[(where, address, how)] for function k: `call` (jal), `hilo` (a
        lui and the offset that pairs with it), `gp` ($gp-relative)."""
        out, hi = [], {}
        for x in range(self.funcs[k], self.fend(k), 4):
            if x in self.data_in_text:
                continue
            i = self.w(x)
            op = i >> 26
            rs, rt, rd = (i >> 21) & 31, (i >> 16) & 31, (i >> 11) & 31
            if op == 0x0F:
                hi[rt] = (i & 0xFFFF) << 16
            elif op == 3:
                out.append((x, (x & 0xF0000000) | ((i & 0x3FFFFFF) << 2), "call"))
            elif op in LO_OPS:
                if rs == 28:
                    out.append((x, (self.gp + s16(i & 0xFFFF)) & 0xFFFFFFFF, "gp"))
                elif rs in hi:
                    out.append((x, (hi[rs] + s16(i & 0xFFFF)) & 0xFFFFFFFF, "hilo"))
                if op in (0x08, 0x09) or op in LOADS:
                    hi.pop(rt, None)
            elif op == 0:
                if (i & 63) in (0x20, 0x21) and (rs in hi) != (rt in hi):
                    hi[rd] = hi[rs] if rs in hi else hi[rt]   # lui at; addu at,at,v0 (jump tables)
                elif rd:
                    hi.pop(rd, None)
            elif op in (0x0A, 0x0B, 0x0C, 0x0D, 0x0E):
                hi.pop(rt, None)
        return out

    def refs(self, k):
        return self._refs[k]

    def masked(self, k):
        """Function k's words with what the linker fills in masked."""
        out = []
        for x in range(self.funcs[k], self.fend(k), 4):
            i = self.w(x)
            op = i >> 26
            if op in (2, 3):
                i &= 0xFC000000
            elif op == 0x0F or (op in LO_OPS and ((i >> 21) & 31) not in (0, 29, 30)):
                i &= 0xFFFF0000
            out.append(i)
        return tuple(out)


# ---------------------------------------------------------------------------
# The evidence

class Evidence:
    """Who refers to what: for every address the code makes (a datum, a
    string, a jump table, a function whose address is taken) the functions
    that make it, for every function its callers, and the words of data
    that point at things."""

    def __init__(self, im):
        self.im = im
        self.users = collections.defaultdict(set)    # address -> function indices
        self.callers = collections.defaultdict(set)  # function index -> callers
        self.ptr_from_data = collections.defaultdict(set)  # address -> data words pointing at it
        gp_max, hilo = 0, set()
        for k in range(len(im.funcs)):
            for x, t, how in im.refs(k):
                s = im.sect(t)
                if s is None:
                    continue
                if s == "text":
                    j = im.findex(t)
                    if im.funcs[j] == t:
                        if how == "call":
                            self.callers[j].add(k)
                        else:
                            self.users[t].add(k)   # a function's address taken
                    continue
                self.users[t].add(k)
                if s == "bss":
                    if how == "gp":
                        gp_max = max(gp_max, t)
                    else:
                        hilo.add(t)
        a = im.a
        for x in range(im.base, a["bss_start"], 4):
            if im.text <= x < im.text_end:
                continue
            if im.sect(im.w(x)) is not None:
                self.ptr_from_data[im.w(x)].add(x)
        # .sbss is what $gp reaches past the bss start; .bss starts with the
        # first thing past that the code reaches only with lui
        self.bss = min((t for t in hilo if t > gp_max), default=a["bss_start"])
        self.rdata_items()

    def data_item_users(self, x, obj_of):
        """The objects whose code uses the datum a word of .data or .sdata
        at x is part of: the nearest address at or below x that code
        refers to, in the same section ({} if there is none)."""
        if not hasattr(self, "_data_refs"):
            self._data_refs = sorted(t for t in self.users if self.im.sect(t) in ("data", "sdata"))
        i = bisect.bisect_right(self._data_refs, x) - 1
        if i < 0 or self.im.sect(self._data_refs[i]) != self.im.sect(x):
            return set()
        return {obj_of[k] for k in self.users[self._data_refs[i]]}

    def section(self, t):
        s = self.im.sect(t)
        if s == "bss" and t < self.bss:
            return "sbss"
        return s

    def section_range(self, sec):
        a = self.im.a
        return {"rdata": (self.im.base, a["text"]), "data": (a["text_end"], a["sdata"]),
                "sdata": (a["sdata"], a["bss_start"]), "sbss": (a["bss_start"], self.bss),
                "bss": (self.bss, a["bss_end"])}[sec]

    def rdata_items(self):
        """.rdata's items in address order: (address, end, kind, users).
        kind J: a jump table (its first word is an address in .text); C: a
        stub of code (`jr ra`, one is there, its address taken by main);
        S: the rest (strings, constants)."""
        im = self.im
        starts = sorted({t for t in self.users if im.sect(t) == "rdata"} |
                        {t for t in self.ptr_from_data if im.sect(t) == "rdata"})
        self.ritems = []
        for i, t in enumerate(starts):
            end = starts[i + 1] if i + 1 < len(starts) else im.text
            first = im.w(t & ~3)
            if t % 4 == 0 and im.text <= first < im.text_end:
                kind = "J"
            elif t % 4 == 0 and first == JR_RA:
                kind = "C"
            else:
                kind = "S"
            if kind == "J":
                # a jump table ends at its last address in .text: a string
                # after it, before the next datum code refers to, is an
                # item of its own that nothing refers to (259C4's first:
                # an object emits its strings before its jump tables).
                # Zeros alone stay the table's (1CCE8's word after its own).
                jend = t + 4
                while jend < end and im.text <= im.w(jend) < im.text_end:
                    jend += 4
                if jend < end and any(im.w(x) for x in range(jend, end & ~3, 4)):
                    self.ritems.append((t, jend, kind, sorted(self.users.get(t, ()))))
                    self.ritems.append((jend, end, "S", []))
                    continue
            self.ritems.append((t, end, kind, sorted(self.users.get(t, ()))))

    def rdata_constraints(self, lo, hi, jtbls_last=True):
        """What .rdata says about functions lo..hi-1.  Only the object that
        emits a string or a jump table refers to it, each object's .rdata
        comes in text order, and (jtbls_last: the game's, not the
        libraries') in each object all of its strings and constants come
        before all of its jump tables.  So:
        glue (a, b, why): functions a..b are one object (a string they
          share, or one placed after another whose users come later);
        cuts (a, b, why): an object starts at one of the functions a+1..b
          (a string after a jump table, or two jump tables a word apart
          mod 8: GCC aligns each to 8 in its object, the linker each
          object's .rdata only to 4)."""
        glue, cuts = [], []
        hi_so_far, hi_item, last_j = -1, None, None
        for t, end, kind, u in self.ritems:
            u = [k for k in u if lo <= k < hi]
            if not u or kind == "C":
                continue
            if len(u) > 1:
                glue.append((u[0], u[-1], f"they share {t:08X}"))
            if u[0] < hi_so_far:
                glue.append((u[0], hi_so_far, f"{t:08X} comes after {hi_item:08X}"))
            if kind == "S" and last_j is not None and jtbls_last:
                jt, ju = last_j
                if u[0] > ju[-1]:
                    cuts.append((ju[-1], u[0], f"string {t:08X} after jump table {jt:08X}"))
                last_j = None
            if kind == "J" and last_j is not None and last_j[0] % 8 != t % 8:
                jt, ju = last_j
                if u[0] > ju[-1]:
                    cuts.append((ju[-1], u[0], f"jump tables {jt:08X} and {t:08X} differ mod 8"))
            if kind == "J":
                last_j = (t, u)
            if u[-1] > hi_so_far:
                hi_so_far, hi_item = u[-1], t
        return glue, cuts

    def order_glue(self, sec, lo, hi, span=0x4000):
        """Glue from the order of .sbss's and .bss's statics, which come in
        text order as .rdata's do: a datum that only functions within `span`
        bytes of each other use (a static, most likely), placed after one
        whose users come later, ties the two groups of users into one
        object.  (.data's and .sdata's order doesn't follow the text: the
        game's initialised globals are defined far from where they are
        used.)"""
        im = self.im
        s_lo, s_hi = self.section_range(sec)
        items = []
        for t, u in sorted(self.users.items()):
            if not s_lo <= t < s_hi:
                continue
            u = sorted(k for k in u if lo <= k < hi)
            if not u or im.fend(u[-1]) - im.funcs[u[0]] > span:
                continue
            items.append((t, u))
        glue = []
        hi_so_far, hi_item = -1, None
        for t, u in items:
            if u[0] < hi_so_far:
                glue.append((u[0], hi_so_far, f"{sec} {t:08X} comes after {hi_item:08X}"))
            if u[-1] > hi_so_far:
                hi_so_far, hi_item = u[-1], t
        return glue


def lib_start(ev):
    """The libraries' first function: the lowest past crt0 (function 0) from
    which on no function calls one before it (Psy-Q's libraries don't call
    the game)."""
    n = len(ev.im.funcs)
    mincallee = list(range(n))
    for j, cs in ev.callers.items():
        for c in cs:
            mincallee[c] = min(mincallee[c], j)
    suf, out = n, n
    for k in range(n - 1, 1, -1):
        suf = min(suf, mincallee[k])
        if suf >= k:
            out = k
    return out


def lib_data_start(ev, sec, L):
    """Where the libraries' part of a section starts: the address that best
    separates what only the game (functions 1 to L-1) refers to, below, from
    what only crt0 and the libraries do (function 0, L on), above; None if
    the libraries have nothing there."""
    im = ev.im
    s_lo, s_hi = ev.section_range(sec)
    items = []
    for t, u in sorted(ev.users.items()):
        if not s_lo <= t < s_hi or (sec == "rdata" and t % 4 == 0 and im.w(t) == JR_RA):
            continue
        lib = all(k == 0 or k >= L for k in u)
        if lib or all(0 < k < L for k in u):
            items.append((t, lib))
    if not any(lib for _, lib in items):
        return None
    game_from = sum(1 for _, lib in items if not lib)
    best, at, lib_below = game_from, 0, 0
    for i, (t, lib) in enumerate(items):
        if lib_below + game_from < best:
            best, at = lib_below + game_from, i
        lib_below += lib
        game_from -= not lib
    return items[at][0]


# ---------------------------------------------------------------------------
# Cutting the text

def graph(ev, lo, hi, located):
    """Functions lo..hi-1 as a weighted graph.  Everything they refer to that
    `located` accepts (a datum, a string, a function called or whose address
    is taken) joins its users (and a function called, its callers) pairwise
    by 1/(users-1): each user's share of a thing is 1, however many share
    it."""
    adj = [collections.defaultdict(float) for _ in range(hi - lo)]
    groups = [u for t, u in ev.users.items() if located(t)]
    groups += [cs | {j} for j, cs in ev.callers.items() if lo <= j < hi]
    for u in groups:
        u = sorted(k - lo for k in u if lo <= k < hi)
        m = len(u)
        for x in range(m):
            for y in range(x + 1, m):
                adj[u[y]][u[x]] += 1.0 / (m - 1)
    return adj


def degrees(adj):
    deg = [0.0] * len(adj)
    for v in range(len(adj)):
        for a, w in adj[v].items():
            deg[v] += w
            deg[a] += w
    return deg


def segment(adj, forbid=(), need=()):
    """The cut of functions 0..n-1 into runs, each one object, with the
    highest modularity (Newman's: the weight inside each run less what
    chance would put there, (its degrees / 2W) squared), by dynamic
    programming over the runs' ends.  forbid: functions a run may not start
    at; need: (a, b) pairs that may not be in one run.  Each run also costs
    a hair, so that a function nothing ties to anything joins the run before
    it rather than standing alone.  Returns the runs' starts."""
    n = len(adj)
    deg = degrees(adj)
    total = sum(deg) / 2
    if total == 0:
        return [0]
    min_start = [0] * (n + 1)   # for a run ending before j: its lowest start
    for a, b in need:
        for j in range(b + 1, n + 1):
            min_start[j] = max(min_start[j], a + 1)
    for j in range(1, n + 1):
        min_start[j] = max(min_start[j], min_start[j - 1])
    forbid = set(forbid)
    degsum = [0.0]
    for d in deg:
        degsum.append(degsum[-1] + d)
    best = [None] * (n + 1)
    back = [0] * (n + 1)
    best[0] = 0.0
    inner = [0.0] * n   # inner[i]: the weight inside [i, j)
    for j in range(1, n + 1):
        add = [0.0] * j
        for a, w in adj[j - 1].items():
            add[a] += w
        acc = 0.0
        for i in range(j - 1, -1, -1):
            acc += add[i]
            inner[i] += acc
        for i in range(min_start[j], j):
            if (i and i in forbid) or best[i] is None:
                continue
            d = (degsum[j] - degsum[i]) / (2 * total)
            q = best[i] + inner[i] / total - d * d - 1e-9
            if best[j] is None or q >= best[j]:
                best[j], back[j] = q, i
    starts, j = [], n
    while j > 0:
        starts.append(back[j])
        j = back[j]
    return sorted(starts)


def cut_stats(adj, starts):
    """For each cut (each start but the first): the weight joining the runs
    on either side of it, and what chance would put there."""
    deg = degrees(adj)
    total = sum(deg) / 2 or 1.0
    bounds = list(starts) + [len(adj)]
    out = {}
    for p, a, b in zip(bounds, bounds[1:], bounds[2:]):
        link = sum(w for v in range(a, b) for x, w in adj[v].items() if p <= x < a)
        out[a] = (link, sum(deg[p:a]) * sum(deg[a:b]) / (2 * total))
    return out


# A cut the graph alone makes is kept only where both sides have this much
# weight to go by and what joins them is at most this share of chance.
MIN_EXPECTED = 0.5
MAX_LINK = 0.5


def prune(adj, starts, need):
    """Drop, weakest first, the cuts the graph doesn't show clearly, but
    none that a needed cut rests on."""
    starts = list(starts)
    while True:
        stats = cut_stats(adj, starts)
        weak = []
        for a, (link, exp) in stats.items():
            others = [s for s in starts if s != a]
            if any(x < a <= y and not any(x < s <= y for s in others) for x, y in need):
                continue
            if exp < MIN_EXPECTED or link > MAX_LINK * exp:
                weak.append((link - MAX_LINK * exp, -exp, a))
        if not weak:
            return starts, stats
        starts.remove(max(weak)[2])


def cut_text(ev, lo, hi, located, explain, game=True, hand=()):
    """Cut functions lo..hi-1 into objects: [(function index, evidence)].
    For the libraries (game False), .sbss's and .bss's order doesn't count
    (their .bss holds commons and buffers in no order the text shows), and
    their objects' jump tables come with each function's strings, not
    after all of them (libcd's 80080C18 has its jump table before the next
    function's strings).  hand: [(a, b, why)], runs of handwritten
    functions (hand_blocks()), each an object of its own."""
    im = ev.im
    f = im.funcs
    glue, cuts = ev.rdata_constraints(lo, hi, jtbls_last=game)
    for sec in ("sbss", "bss") if game else ():
        glue += ev.order_glue(sec, lo, hi)
    forbid = set()
    for a, b, why in glue:
        forbid |= set(range(a + 1 - lo, b + 1 - lo))
    for a, b, why in hand:
        forbid |= set(range(a + 1 - lo, b - lo))
        cuts.append((a - 1, a, f"handwritten from {f[a]:08X}"))
        if b < hi:
            cuts.append((b - 1, b, f"handwritten to {f[b - 1]:08X}"))
    need = [(a - lo, b - lo) for a, b, why in cuts]
    adj = graph(ev, lo, hi, located)
    starts, stats = prune(adj, segment(adj, forbid, need), need)
    if explain:
        for a, b, why in glue:
            explain.append(f"  glue {f[a]:08X}..{f[b]:08X}: {why}")
        for a, b, why in cuts:
            explain.append(f"  cut  {f[a]:08X}|..|{f[b]:08X}: {why}")
    out = []
    for s in starts:
        k = s + lo
        why = [w for a, b, w in cuts if a < k <= b and not any(a < t + lo <= b for t in starts if t != s)]
        if s == 0:
            ev_s = "the game's first function" if game else "the libraries' first function"
        else:
            link, exp = stats[s]
            ev_s = f"graph: link {link:.2f}, chance {exp:.2f}"
            h = [w for a, b, w in hand if a == k]
            if h:
                ev_s = f"handwritten: {h[0]}"
            elif any(b == k for a, b, w in hand):
                ev_s = f"after handwritten code; {ev_s}"
            elif why:
                ev_s = f"rdata: {why[0]}; {ev_s}"
        out.append((k, ev_s))
    return out


# ---------------------------------------------------------------------------
# Cutting the data

def lis(seq):
    """The longest subsequence of [(key, value)] whose values don't
    decrease, as indices."""
    tails, tail_idx, prev = [], [], [None] * len(seq)
    for i, (_, v) in enumerate(seq):
        k = bisect.bisect_right(tails, v)
        if k == len(tails):
            tails.append(v)
            tail_idx.append(i)
        else:
            tails[k] = v
            tail_idx[k] = i
        prev[i] = tail_idx[k - 1] if k else None
    out, i = [], tail_idx[-1] if tail_idx else None
    while i is not None:
        out.append(i)
        i = prev[i]
    return out[::-1]


def cut_section(ev, sec, lo_addr, hi_addr, obj_of, min_items, jtbls_last):
    """Where each object's part of a section starts, between lo_addr and
    hi_addr: {object index: address}.  A datum all of whose users are in one
    object is that object's (a string, a jump table, a static; for .data
    and .sdata, often a global defined there); the longest run of those in
    which objects come in text order fixes the cuts, each at its object's
    first datum there; an object needs min_items in that run for a cut.  What
    lies between stays with the cut before; the first cut moves down to
    lo_addr."""
    seq, claimed = [], {}
    code_stub = {t for t, end, kind, u in ev.ritems if kind == "C"}
    for t in sorted(ev.users):
        if not lo_addr <= t < hi_addr or ev.section(t) != sec or t in code_stub:
            continue
        objs = {obj_of[k] for k in ev.users[t]}
        # crt0's few words are the libraries' (it sets them up for them)
        if len(objs) == 1 and 0 not in objs:
            seq.append((t, objs.pop()))
    if sec == "rdata" and jtbls_last:
        # a string only data points at is the object's whose data holds the
        # pointer (a literal is emitted by the file that uses it): where the
        # pointing words' data is used by one object's code alone, the
        # string is that object's datum too (48EB4's movies' names, 4B16C's
        # "BASCUS-94902", 8E34's "SteelReign 1.4"); unless that object's jump
        # tables come before it (3370 points at 800101FC, the font's
        # characters, from .sdata it reaches through $gp: as a common, or
        # from a file of its own)
        last_j = {}
        for t, end, kind, u in ev.ritems:
            objs = {obj_of[k] for k in u}
            if kind == "J" and len(objs) == 1:
                last_j[objs.pop()] = t
        for t in sorted(ev.ptr_from_data):
            if not lo_addr <= t < hi_addr or ev.section(t) != sec or t in ev.users:
                continue
            objs = set()
            for x in ev.ptr_from_data[t]:
                objs |= ev.data_item_users(x, obj_of)
            if len(objs) == 1 and 0 not in objs and last_j.get(next(iter(objs)), t) >= t:
                claimed[t] = objs.pop()
                seq.append((t, claimed[t]))
        seq.sort()
    chain = [seq[i] for i in lis(seq)]
    count = collections.Counter(o for _, o in chain)
    first = {}
    for t, o in chain:
        if count[o] >= min_items and o not in first:
            first[o] = t
    # keep only the cuts nothing contradicts: every datum of an object
    # before o's below it, every datum of o's and later ones' from it on
    for o, t in list(first.items()):
        wrong = [(a, p) for a, p in seq if (a < t) != (p < o)]
        if wrong:
            del first[o]
    loose = []
    if sec == "rdata" and jtbls_last:
        # an object's strings come before its jump tables, so what follows
        # the last jump table before a cut (strings only data points at) is
        # a later object's: the next one's, unless its jump tables say its
        # .rdata starts elsewhere (GCC aligns them to 8 in the object, the
        # linker the object to 4).  Then those strings are an object of
        # their own that has no code (a table of strings, most likely), and
        # the next object starts at the last place before its first datum
        # its jump tables allow.
        items = ev.ritems
        starts = [t for t, end, kind, u in items]
        cuts = sorted(first.values())
        for o, t in sorted(first.items(), key=lambda x: x[1]):
            i = bisect.bisect_left(starts, t)
            j = i - 1
            def others(item):
                if item[3]:
                    return {obj_of[k] for k in item[3]} != {o}
                return item[0] in claimed and claimed[item[0]] != o

            while j >= 0 and items[j][0] >= lo_addr and items[j][2] != "J" and not others(items[j]):
                j -= 1
            if j < 0 or items[j][0] < lo_addr or items[j][2] != "J" or items[j][1] >= t:
                continue
            after_j = items[j][1]
            nxt = min([c for c in cuts if c > t] + [hi_addr])
            jt = [x for x, end, kind, u in items if t <= x < nxt and kind == "J"
                  and {obj_of[k] for k in u} == {o}]
            ok = [x for x in starts[j + 1:i + 1] if all((y - x) % 8 == 0 for y in jt)]
            if not jt or after_j in ok:
                first[o] = after_j
            elif ok:
                loose.append(after_j)
                first[o] = ok[-1]
    # an object's part of a section starts aligned, at or before its first
    # datum there
    first = {o: max(t & ~3, lo_addr) for o, t in first.items()}
    if first:
        o = min(first, key=lambda o: first[o])
        first[o] = lo_addr
    return first, loose


# ---------------------------------------------------------------------------
# The objects

SECTIONS = ("rdata", "data", "sdata", "sbss", "bss")


class Obj:
    def __init__(self, name, text, why):
        self.name, self.text, self.why = name, text, why
        self.starts = {}   # section -> address


class LibObject:
    """One line of lib_objects.<v>.txt."""

    def __init__(self, start, end, lib, obj):
        self.start, self.end, self.lib, self.obj = start, end, lib, obj
        self.key = (lib, obj)
        # named only where the line names one object: `|` is objects with
        # the same code, `?` code no signature explains
        if "|" in lib + obj or "?" in (lib, obj):
            self.name = None
        else:
            strip = lambda x, ext: x[:-len(ext)] if x.upper().endswith(ext) else x  # noqa: E731
            self.name = f"{strip(lib, '.LIB').lower()}/{strip(obj, '.OBJ').lower()}"

    def why(self):
        if self.name is None and "?" in (self.lib, self.obj):
            return "lib_objects: code no signature explains"
        if self.name is None:
            return f"lib_objects: {self.lib} {self.obj} (the same code, not named)"
        return f"lib_objects: {self.lib} {self.obj}"


def read_lib_objects(v):
    """lib_objects.<v>.txt (tools/gen_symbols.py writes it; docs/LIBRARIES.md),
    if it is there: [LibObject] in address order.  One line per object,
    `start end library object releases`, `#` starting a comment: its text
    from start to end (exclusive), e.g. `0x80071D18 0x80071E8C LIBSPU.LIB
    S_INI.OBJ 3.6.10,3.6.11`; objects with the same code have their
    candidates' libraries and objects as `|`-separated lists, and code no
    signature explains is `? ? -`."""
    p = lib_path(v)
    if not os.path.exists(p):
        return []
    out = []
    with open(p) as fh:
        for n, line in enumerate(fh, 1):
            cols = line.split("#", 1)[0].split()
            if not cols:
                continue
            assert len(cols) == 5, f"{p}:{n}: expected start end library object releases"
            out.append(LibObject(int(cols[0], 16), int(cols[1], 16), cols[2], cols[3]))
    out.sort(key=lambda lo: lo.start)
    assert all(x.end <= y.start for x, y in zip(out, out[1:])), f"{p}: objects overlap"
    return out


def claim_pointed_rdata(ev, objs, first_lib, lo_addr):
    """In the libraries' .rdata: strings only data points at (a table of
    names) are the object's whose .data holds the pointers, so the .rdata
    of an object that owns them starts with them.  (libcd's command and
    interrupt names: their tables are in libcd/bios's .data, and so the
    strings put its jump table 8-aligned in its .rdata, as GCC aligns
    them.)"""
    def owner(x):
        sec = ev.section(x)
        best = None
        for i in range(first_lib, len(objs)):
            t = objs[i].starts.get(sec)
            if t is not None and t <= x and (best is None or t >= objs[best].starts[sec]):
                best = i
        return best

    items = ev.ritems
    starts = [t for t, end, kind, u in items]
    for i in range(first_lib, len(objs)):
        t = objs[i].starts.get("rdata")
        if t is None or t == lo_addr:
            continue
        prev = max(o.starts["rdata"] for o in objs if "rdata" in o.starts and o.starts["rdata"] < t)
        j = bisect.bisect_left(starts, t) - 1
        new = t
        while j >= 0 and items[j][0] > prev and not items[j][3]:
            owners = {owner(x) for x in ev.ptr_from_data.get(items[j][0], ())}
            if owners != {i}:
                break
            new = items[j][0]
            j -= 1
        objs[i].starts["rdata"] = new & ~3


def handwritten(im, k):
    """What in function k GCC (with maspsx as ASPSX) never emits: addi,
    add and sub (it uses addiu, addu, subu), a move as `or` with $zero (it
    moves with addu), `xor r,x,x` or `and r,$0,$0` for a zero, a frame
    without the 16 bytes for a call's arguments.  [] for compiled code;
    the GTE's coprocessor instructions (inline asm in C) don't count."""
    why = set()
    calls = False
    for x in range(im.funcs[k], im.fend(k), 4):
        if x in im.data_in_text:
            continue
        i = im.w(x)
        op, fn = i >> 26, i & 63
        rs, rt, rd = (i >> 21) & 31, (i >> 16) & 31, (i >> 11) & 31
        if op == 0x08:
            why.add("addi")
        elif op == 0 and fn in (0x20, 0x22):
            why.add("add/sub")
        elif op == 0 and fn == 0x25 and rd and 0 in (rs, rt):
            why.add("or as a move")
        elif op == 0 and fn == 0x26 and rd and rs == rt:
            why.add("xor for zero")
        elif op == 0 and fn == 0x24 and rd and rs == 0 and rt == 0:
            why.add("and for zero")
        if op == 3 or (op == 0 and fn == 9):
            calls = True
    first = im.w(im.funcs[k])
    if calls and first >> 16 == 0x27BD and -s16(first & 0xFFFF) < 0x18:
        why.add("a frame with no room for arguments")
    return sorted(why)


def compiled(im, k):
    """Whether function k starts as GCC's do: a frame of 0x18 or more
    saving ra, or (a leaf) none."""
    first = im.w(im.funcs[k])
    return first >> 16 == 0x27BD and -s16(first & 0xFFFF) >= 0x18


def hand_blocks(im, lo, hi):
    """[(a, b, why)]: runs of functions a..b-1 in lo..hi-1 that are
    handwritten (handwritten()), joined across functions that show
    nothing either way (no GCC frame) between two that are."""
    hand = {k: handwritten(im, k) for k in range(lo, hi)}
    out = []
    k = lo
    while k < hi:
        if not hand[k]:
            k += 1
            continue
        a, b, why = k, k + 1, set(hand[k])
        j = b
        while j < hi and not (hand[j] == [] and compiled(im, j)):
            if hand[j]:
                b, why = j + 1, why | set(hand[j])
            j += 1
        out.append((a, b, ", ".join(sorted(why))))
        k = b
    return out


def find_objects(im, explain=None):
    """us's objects: [Obj] in text order."""
    ev = Evidence(im)
    f = im.funcs
    n = len(f)
    libs = im.libs
    L = lib_start(ev)
    if libs:
        # the libraries start where their list says
        L = im.findex(libs[0].start)
        assert f[L] == libs[0].start
    lds = {sec: lib_data_start(ev, sec, L) for sec in SECTIONS}

    def in_game(t):
        sec = ev.section(t)
        if sec == "text":
            return t < f[L]
        return lds[sec] is None or t < lds[sec]

    if explain is not None:
        explain.append(f"crt0 {f[0]:08X}; the game {f[1]:08X}; the libraries {f[L]:08X}; "
                       "their data: " + ", ".join(f"{s} {a:08X}" for s, a in lds.items() if a))
        explain.append("game:")
    cuts = [(f[0], "crt0 (Psy-Q's __SN_ENTRY_POINT)", None)]
    # handwritten asm is an object of its own (a .s file, not C): the C on
    # either side of it is cut there
    hand = hand_blocks(im, 1, L)
    for a, b, why in hand:
        if explain is not None:
            explain.append(f"  hand {f[a]:08X}..{f[b - 1]:08X}: {why}")
    cuts += [(f[k], why, None) for k, why in cut_text(ev, 1, L, in_game, explain, hand=hand)]
    if libs:
        # the libraries' list (from their signatures) is their objects;
        # where it leaves a hole or stops short, a piece of its own
        ends = {lo.end for lo in libs}
        cuts += [(lo.start, lo.why(), lo.name) for lo in libs]
        cuts += [(e, "after the last object of lib_objects", None) for e in ends
                 if e < im.text_end and not any(lo.start == e for lo in libs)]
    else:
        if explain is not None:
            explain.append("libraries (no lib_objects):")
        lib_cuts = [(f[k], why, None) for k, why in
                    cut_text(ev, L, n, lambda t: not in_game(t), explain, game=False)]
        lib_cuts[0] = (f[L], "the libraries' first function: nothing from here on calls back", None)
        cuts += lib_cuts
    cuts.sort()
    objs = [Obj(name or f"{im.off(x):X}", x, why) for x, why, name in cuts]
    starts = [o.text for o in objs]
    obj_of = [bisect.bisect_right(starts, f[k]) - 1 for k in range(n)]
    first_lib = obj_of[L]
    data_only = []
    for sec in SECTIONS:
        s_lo, s_hi = ev.section_range(sec)
        mid = lds[sec] if lds[sec] is not None else s_hi
        min_items = 2 if sec in ("data", "sdata") else 1
        for lo_a, hi_a in ((s_lo, mid), (mid, s_hi)):
            if lo_a >= hi_a:
                continue
            first, loose = cut_section(ev, sec, lo_a, hi_a, obj_of, min_items, lo_a == s_lo)
            for o, t in first.items():
                objs[o].starts[sec] = t
            for t in loose:
                o = Obj(f"{im.off(t):X}", None, f"{sec} with no code: strings after a jump table "
                        "that the next object's jump tables say aren't its")
                o.starts[sec] = t
                data_only.append(o)
            # the game's part of a section starts with its first object's
            # where nothing is cut, the libraries' with their first object's
            if not any(o.starts.get(sec) == lo_a for o in objs):
                objs[1 if lo_a == s_lo else first_lib].starts[sec] = lo_a
    if lds["rdata"] is not None:
        claim_pointed_rdata(ev, objs, first_lib, lds["rdata"])
    # an object with no code goes before the first whose data comes after its
    for d in data_only:
        sec, t = next(iter(d.starts.items()))
        k = next(i for i, o in enumerate(objs) if o.text is not None and o.starts.get(sec, 0) > t)
        objs.insert(k, d)
    return objs, ev


# ---------------------------------------------------------------------------
# us and eu

def align_functions(us, other):
    """[(us function index, other's)]: the two lists aligned on their masked
    bodies (difflib); in a run that differs, paired in order as far as both
    go."""
    a = [us.masked(k) for k in range(len(us.funcs))]
    b = [other.masked(k) for k in range(len(other.funcs))]
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    pairs = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag in ("equal", "replace"):
            for d in range(min(i2 - i1, j2 - j1)):
                pairs[i1 + d] = j1 + d
    return pairs


def address_map(us, other, pairs):
    """{us address: other's} for what aligned functions refer to, read off
    the same instructions in both (the most common answer, where they
    differ)."""
    votes = collections.defaultdict(collections.Counter)
    for i, j in pairs.items():
        ra, rb = us.refs(i), other.refs(j)
        oa = {x - us.funcs[i]: (t, how) for x, t, how in ra}
        for x, t, how in rb:
            m = oa.get(x - other.funcs[j])
            if m and m[1] == how:
                votes[m[0]][t] += 1
    return {a: c.most_common(1)[0][0] for a, c in votes.items()}


def map_objects(us, objs, other):
    """The same objects in another version, by us's: each text start at the
    function us's aligns with (or, where us's has no partner, the one after
    the partner of the function before it), each data start where the code
    that refers to us's datum refers to in the other version (or as far
    from the nearest one mapped as in us)."""
    pairs = align_functions(us, other)
    amap = address_map(us, other, pairs)
    ev_us, ev_other = Evidence(us), Evidence(other)
    lib_map = {}
    if us.libs and [lo.key for lo in us.libs] == [lo.key for lo in other.libs]:
        lib_map = {x.start: y.start for x, y in zip(us.libs, other.libs)}
    out = []
    for o in objs:
        k = us.findex(o.text) if o.text is not None else None
        if o.text is None:
            text, why = None, o.why
        elif o.text in lib_map:
            text, why = lib_map[o.text], o.why
        elif k in pairs and o.text - us.funcs[k] < other.fend(pairs[k]) - other.funcs[pairs[k]]:
            # (a library object's start can be inside what we took for one
            # function: then as far into the other's)
            text, why = other.funcs[pairs[k]] + o.text - us.funcs[k], o.why
        else:
            p = max(i for i in pairs if i < k)
            text, why = other.fend(pairs[p]), f"{o.why}; here after where us's {us.funcs[p]:08X} is"
        m = Obj(o.name, text, why)
        for sec, t in o.starts.items():
            if t == ev_us.section_range(sec)[0]:
                m.starts[sec] = ev_other.section_range(sec)[0]
            elif t in amap:
                m.starts[sec] = amap[t]
            else:
                near = [a for a in amap if a <= t and us.sect(a) == us.sect(t)]
                base = max(near) if near else None
                m.starts[sec] = amap[base] + t - base if base is not None else t
        out.append(m)
    return out


# ---------------------------------------------------------------------------
# The lists

def render(v, im, objs):
    lines = [
        f"# Generated by tools/objects.py from {im.a['exe']}"
        + (" and SCUS_949.02" if v != "us" else "") + ": don't edit, change the tool.",
        "# The executable's objects, in link order (docs/LAYOUT.md, \"Objects\").",
        "# Each: its name (us's image offset of its text, the same in every",
        "# version; a library's <library>/<object>), where its text starts (\"-\":",
        "# it has none), and where its part of each other section starts (\"-\":",
        "# none cut for it there; what it has there stays with the piece",
        "# before), all in this version; then the evidence for the text's start"
        + (" (us's, mapped here)." if v != "us" else "."),
        "#",
        "# name                 text     rdata    data     sdata    sbss     bss",
    ]
    for o in objs:
        cols = [f"{o.text:08X}" if o.text is not None else "-"]
        cols += [f"{o.starts[s]:08X}" if s in o.starts else "-" for s in SECTIONS]
        lines.append(f"{o.name:20} " + " ".join(f"{c:8}" for c in cols) + f"  # {o.why}")
    return "\n".join(lines) + "\n"


def main():
    args = sys.argv[1:]
    check = "--check" in args
    explain = [] if "--explain" in args else None
    missing = [v for v in VERSIONS if not layout.have_exe(v)]
    if missing:
        msg = f"objects.py: no executable for {' '.join(missing)} (needs the disc in disc/<v>/)"
        if check:
            print(msg + ", not checked")
            return
        sys.exit(msg)
    us = Image("us")
    us_objs, ev = find_objects(us, explain)
    if explain is not None:
        print("\n".join(explain))
        print(render("us", us, us_objs), end="")
        return
    texts = {"us": render("us", us, us_objs)}
    for v in VERSIONS[1:]:
        other = Image(v)
        texts[v] = render(v, other, map_objects(us, us_objs, other))
    bad = []
    for v, text in texts.items():
        p = out_path(v)
        if check:
            if not os.path.exists(p) or open(p).read() != text:
                bad.append(os.path.basename(p))
        else:
            with open(p, "w") as fh:
                fh.write(text)
    if bad:
        sys.exit(" ".join(bad) + ": out of date, run tools/objects.py")


if __name__ == "__main__":
    main()

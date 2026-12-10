#!/usr/bin/env python3
"""Find Psy-Q's library objects in the executable's .text (docs/LIBRARIES.md).

The references are lab313ru/psx_psyq_signatures (tools/get_psyq_sigs.sh): for
every object of every Psy-Q release's libraries, its .text as bytes with the
relocated ones masked (`??`), and the offsets of the symbols it defines.  An
object matches where its bytes, masked bytes aside, are the executable's.

Every release's signatures are tried, so an object is matched whichever
release it came from, and the releases whose signature matches are its
evidence.  Where they are placed:

  * The libraries are the end of .text: the region starts at the first
    object of 0x100 bytes or more whose signature matches once in all of
    .text.  A match before that (a short one in the game's code) is not
    taken.
  * Longest first, a match is taken if it overlaps nothing taken already and
    its signature has no other match in the region outside what is taken.
    A short signature (a BIOS call's stub, a one-call wrapper) often matches
    several places; it is placed only once every other place it matches is
    explained by a longer object.  Repeated until nothing more is placed.
  * Objects with the same bytes (two libraries' copies of one stub, or two
    different functions that compile to the same code) are one match with
    several candidates.  Where the candidates define the same names at the
    same offsets the names are proven; where they don't, the match is
    ambiguous and nothing is named.

    libmatch.py <v>      the matches and the gaps in the region, as a report
"""
import glob
import json
import os
import re
import sys
from collections import defaultdict

import layout

ROOT = layout.ROOT
SIGDIR = os.path.join(ROOT, "tools", "psyq_sigs")
ANCHOR = 0x100
STAMP = 8  # the stamp's bytes: masked, and reported
GENERIC = re.compile(r"^(loc|text)_[0-9A-F]+$")


def release(d):
    """A signature directory's name as Psy-Q's version: 3611 -> 3.6.11, 400 -> 4.0."""
    return f"{d[0]}.{d[1]}.{d[2:]}" if len(d) == 4 else f"{d[0]}.{d[1]}"


def release_key(r):
    return tuple(int(x) for x in r.split("."))


def load_sigs():
    """{signature: [(release, library, object, ((name, offset), ...))]}"""
    if not os.path.isdir(SIGDIR):
        sys.exit(f"no {SIGDIR}: run tools/get_psyq_sigs.sh")
    sigs = defaultdict(list)
    for d in sorted(os.listdir(SIGDIR)):
        if not d.isdigit():
            continue
        for f in sorted(glob.glob(os.path.join(SIGDIR, d, "*.json"))):
            lib = os.path.basename(f)[:-len(".json")]
            with open(f) as fh:
                for o in json.load(fh):
                    if not o.get("sig"):
                        continue
                    names = tuple((l["name"], l["offset"]) for l in o["labels"]
                                  if not GENERIC.match(l["name"]))
                    sig = o["sig"].split()
                    if is_stamped(sig):
                        sig = ["??"] * STAMP + sig[STAMP:]
                    sigs[" ".join(sig)].append((release(d), lib, o["name"], names))
    return sigs


def is_stamped(sig):
    """An object whose .text starts with its library's stamp (one object per
    library has it: `40 CD` or `50 73`, the library, a date, the version)."""
    return len(sig) > STAMP and sig[:2] in (["40", "CD"], ["50", "73"])


def pattern(sig):
    out = b""
    for t in sig.split():
        out += b"." if t == "??" else re.escape(bytes([int(t, 16)]))
    return re.compile(out, re.S)


def find_all(rx, text):
    pos = 0
    while True:
        m = rx.search(text, pos)
        if not m:
            return
        if m.start() % 4 == 0:
            yield m.start()
        pos = m.start() + 1


class Match:
    def __init__(self, start, size, cands):
        self.start, self.size = start, size
        self.end = start + size
        # (library, object) -> releases, names
        self.objects = defaultdict(set)
        self.names = {}
        for rel, lib, obj, names in cands:
            self.objects[(lib, obj)].add(rel)
            self.names[(lib, obj)] = names

    def add(self, cands):
        for rel, lib, obj, names in cands:
            self.objects[(lib, obj)].add(rel)
            self.names[(lib, obj)] = names

    @property
    def proven_names(self):
        """The names, if every candidate defines the same ones; else None."""
        sets = {tuple(sorted(n)) for n in self.names.values()}
        return list(sets.pop()) if len(sets) == 1 else None

    def releases(self, key=None):
        rels = set().union(*self.objects.values()) if key is None else self.objects[key]
        return sorted(rels, key=release_key)


def match(v):
    """(the primary release, region start, text end, [Match] placed, sorted, [(start, end)] gaps,
    [Match] rejected before the region)."""
    a = layout.analyse(v)
    with open(layout.exe_path(v), "rb") as f:
        img = f.read()[0x800:]
    t0, t1 = a["text"], a["text_end"]
    text = img[t0 - a["t_addr"]:t1 - a["t_addr"]]

    sigs = load_sigs()
    hits = {}  # signature -> [address]
    for sig in sigs:
        found = [t0 + h for h in find_all(pattern(sig), text)]
        if found:
            hits[sig] = found

    # one Match per (address, size): every signature found there
    by_place = {}
    sig_of = defaultdict(list)  # (address, size) -> signatures
    for sig, addrs in hits.items():
        size = len(sig.split())
        for addr in addrs:
            key = (addr, size)
            if key in by_place:
                by_place[key].add(sigs[sig])
            else:
                by_place[key] = Match(addr, size, sigs[sig])
            sig_of[key].append(sig)

    anchors = [m.start for (addr, size), m in by_place.items()
               if size >= ANCHOR and all(len(hits[s]) == 1 for s in sig_of[(addr, size)])]
    region = min(anchors)

    placed = []

    def free(s, e):
        return all(e <= m.start or s >= m.end for m in placed)

    pending = sorted((m for (addr, _), m in by_place.items() if addr >= region),
                     key=lambda m: (-m.size, m.start))
    changed = True
    while changed:
        changed = False
        for m in list(pending):
            if not free(m.start, m.end):
                pending.remove(m)
                continue
            others = [h for s in sig_of[(m.start, m.size)] for h in hits[s]
                      if h != m.start and h >= region and free(h, h + m.size)]
            if others:
                continue
            placed.append(m)
            pending.remove(m)
            changed = True
            break  # longest first again, with this one taken
    # what abuts the region's start and nothing else explains is the
    # libraries' too (the objects before the first anchor)
    while True:
        before = [m for (addr, _), m in by_place.items() if m.end == region and free(m.start, m.end)
                  and all(h == m.start or not region <= h < t1 or not free(h, h + m.size)
                          for s in sig_of[(m.start, m.size)] for h in hits[s])]
        if not before:
            break
        m = max(before, key=lambda m: m.size)
        placed.append(m)
        region = m.start
    placed.sort(key=lambda m: m.start)
    # the release most of the code is from; where some of a match's
    # candidates are from it, the others (older or newer libraries' objects
    # with the same bytes) are dropped
    weight = defaultdict(int)
    for m in placed:
        for r in m.releases():
            weight[r] += m.size
    primary = max(weight, key=lambda r: (weight[r], release_key(r)))
    for m in placed:
        m.primary = primary
        keep = [k for k, rels in m.objects.items() if primary in rels]
        if keep:
            m.objects = defaultdict(set, {k: m.objects[k] for k in keep})
            m.names = {k: m.names[k] for k in keep}
        m.stamp = None
        if any(s.startswith("?? " * STAMP) for s in sig_of[(m.start, m.size)]):
            o = m.start - a["t_addr"]
            m.stamp = img[o:o + STAMP]

    gaps = []
    cur = region
    for m in placed:
        if m.start > cur:
            gaps.append((cur, m.start))
        cur = m.end
    if cur < t1:
        gaps.append((cur, t1))
    rejected = sorted((m for (addr, _), m in by_place.items() if addr < region),
                      key=lambda m: m.start)
    return primary, region, t1, placed, gaps, rejected


def calls(v):
    """{target: [addresses of the jal instructions to it]} in .text."""
    a = layout.analyse(v)
    with open(layout.exe_path(v), "rb") as f:
        img = f.read()[0x800:]
    out = defaultdict(list)
    for addr in range(a["text"], a["text_end"], 4):
        w = int.from_bytes(img[addr - a["t_addr"]:addr - a["t_addr"] + 4], "little")
        if w >> 26 == 3:
            out[(addr & 0xF0000000) | ((w & 0x3FFFFFF) << 2)].append(addr)
    return out


def describe(m):
    objs = " | ".join(f"{lib}/{obj} ({','.join(m.releases((lib, obj)))})"
                      for lib, obj in sorted(m.objects))
    return f"{m.start:08X}-{m.end:08X} {objs}"


def main():
    v = sys.argv[1]
    primary, region, end, placed, gaps, rejected = match(v)
    print(f"primary release {primary}")
    print(f"library region {region:08X}-{end:08X} ({end - region:#x} bytes)")
    for m in placed:
        names = m.proven_names
        tag = "" if names is not None else "  AMBIGUOUS"
        stamp = f"  stamp {m.stamp.hex(' ')}" if m.stamp else ""
        print(describe(m) + tag + stamp)
    print(f"{len(placed)} placed, {sum(m.size for m in placed):#x} bytes")
    for s, e in gaps:
        print(f"gap {s:08X}-{e:08X} ({e - s:#x})")
    for m in rejected:
        print(f"not taken, before the region: {describe(m)}")


if __name__ == "__main__":
    main()

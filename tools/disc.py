#!/usr/bin/env python3
"""The disc as named pieces, and back (docs/LAYOUT.md, "The disc").

    disc.py extract <v>          disc/<v>/'s data track -> assets/disc/, checked to rebuild
    disc.py build <v> <out.bin> [<disc path>=<file> ...]
                                 assets/disc/ -> the data track, with built files in place
                                 of assets/disc/files/'s (a file may change size, but not
                                 its number of sectors yet)
    disc.py image <v> <outdir>   a playable image in outdir: the cue sheet (sr.<v>.cue), the
                                 data track built there (sr.<v>.01.bin) and the audio tracks
                                 linked from disc/<v>/, each sha1-checked against sr.<v>.sha1
                                 (not with --no-check)
    disc.py ls <v>               the ISO 9660 tree of disc/<v>/'s data track
    disc.py selftest             the C and Python sector framing agree (no disc needed)

The data track (track 1, Mode 2/2352) is cut into:

- every file of the ISO 9660 tree, as `assets/disc/files/<path>`.  A file
  whose sectors are all Form 1 with the plain subheaders (data, the last one
  also end-of-record and end-of-file) is stored as its user data, cut to the
  size its directory record gives.  Anything else (the movies' and XA audio's
  interleaved Form 1/Form 2 sectors) is stored as raw Mode 2 sectors: 2336
  bytes each, subheader and all.
- the sectors that are no file's (the system area with Sony's licence
  text, the volume descriptors, the path tables, the directories and the
  gaps), as `assets/disc/meta/<lba>.bin`, raw Mode 2 sectors too.
- `assets/disc/layout.yaml`: the order, the tails of files' last sectors
  where they aren't zero, and every sector the framing doesn't reproduce
  (only the track's last one, whose ECC the mastering got wrong).

Sync, headers, EDC and ECC are recomputed (tools/cdsector.py).  The files
can't move yet: the directories are kept as their bytes (docs/ROADMAP.md,
phase 1).  The audio tracks are not split; the cue sheet and the tracks are
copied as they are.
"""

import hashlib
import os
import shutil
import struct
import sys

import yaml

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cdsector  # noqa: E402
from cdsector import SECTOR  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSIONS = {
    "us": "Steel Reign (USA)",
    "eu": "Steel Reign (Europe)",
}
ASSETS = os.path.join(ROOT, "assets", "disc")
PLAIN = bytes((0, 0, 0x08, 0)) * 2
LAST = bytes((0, 0, 0x89, 0)) * 2


def disc_dir(v):
    return os.path.join(ROOT, "disc", v)


def track_path(v, n):
    return os.path.join(disc_dir(v), f"{VERSIONS[v]} (Track {n}).bin")


def cue_path(v):
    return os.path.join(disc_dir(v), f"{VERSIONS[v]}.cue")


class Track:
    def __init__(self, data):
        assert len(data) % SECTOR == 0
        self.data = data
        self.count = len(data) // SECTOR

    def sector(self, lba):
        return self.data[lba * SECTOR:(lba + 1) * SECTOR]

    def subheader(self, lba):
        return self.data[lba * SECTOR + 16:lba * SECTOR + 24]

    def user(self, lba, n):
        """n sectors' Form 1 user data."""
        return b"".join(self.data[(lba + i) * SECTOR + 24:(lba + i) * SECTOR + 24 + 2048] for i in range(n))


def walk_iso(track):
    """(files, dirs): files as (path, lba, size), dirs as (path, lba, size),
    the root first.  Paths have no version suffix (';1')."""
    pvd = track.user(16, 1)
    assert pvd[0] == 1 and pvd[1:6] == b"CD001", "no primary volume descriptor"
    root = pvd[156:156 + 34]
    files, dirs = [], []

    def records(lba, size):
        buf = track.user(lba, (size + 2047) // 2048)[:size]
        i = 0
        while i < len(buf):
            n = buf[i]
            if n == 0:
                i = (i // 2048 + 1) * 2048
                continue
            yield buf[i:i + n]
            i += n

    def walk(lba, size, path):
        dirs.append((path or "/", lba, size))
        for r in records(lba, size):
            ext = struct.unpack_from("<I", r, 2)[0]
            sz = struct.unpack_from("<I", r, 10)[0]
            name = r[33:33 + r[32]]
            if name in (b"\0", b"\1"):
                continue
            name = name.decode("ascii")
            if r[25] & 2:
                walk(ext, sz, f"{path}/{name}")
            else:
                files.append((f"{path}/{name.split(';')[0]}", ext, sz))

    walk(struct.unpack_from("<I", root, 2)[0], struct.unpack_from("<I", root, 10)[0], "")
    return files, dirs


def is_form2(sub):
    return bool(sub[2] & 0x20)


def read_cue(v):
    with open(cue_path(v), "rb") as f:
        return f.read()


def sha1(data):
    return hashlib.sha1(data).hexdigest()


def extract(v):
    with open(track_path(v, 1), "rb") as f:
        track = Track(f.read())
    files, dirs = walk_iso(track)
    owner = [None] * track.count
    entries = []
    for path, lba, size in sorted(files, key=lambda x: x[1]):
        n = (size + 2047) // 2048
        for i in range(lba, lba + n):
            assert owner[i] is None, f"{path} overlaps {owner[i]}"
            owner[i] = path
        subs = [track.subheader(lba + i) for i in range(n)]
        plain = n > 0 and all(s == PLAIN for s in subs[:-1]) and subs[-1] == LAST
        e = {"lba": lba, "sectors": n, "file": path.lstrip("/"), "size": size}
        out = os.path.join(ASSETS, "files", path.lstrip("/"))
        os.makedirs(os.path.dirname(out), exist_ok=True)
        if plain:
            data = track.user(lba, n)
            with open(out, "wb") as f:
                f.write(data[:size])
            tail = data[size:]
            if tail.strip(b"\0"):
                e["tail"] = tail.hex()
        else:
            e["raw"] = True
            with open(out, "wb") as f:
                for i in range(n):
                    f.write(track.sector(lba + i)[16:])
        entries.append(e)

    # the sectors no file owns, in runs
    os.makedirs(os.path.join(ASSETS, "meta"), exist_ok=True)
    i = 0
    while i < track.count:
        if owner[i] is not None:
            i += 1
            continue
        j = i
        while j < track.count and owner[j] is None:
            j += 1
        name = f"meta/{i:06d}.bin"
        with open(os.path.join(ASSETS, name), "wb") as f:
            for k in range(i, j):
                f.write(track.sector(k)[16:])
        entries.append({"lba": i, "sectors": j - i, "meta": name})
        i = j
    entries.sort(key=lambda e: e["lba"])

    layout = {
        "version": v,
        "sectors": track.count,
        "track1_sha1": sha1(track.data),
        "entries": entries,
        "fixups": [],
    }
    write_layout(layout)
    built = bytearray(build(layout))
    if built != track.data:
        # keep what the framing gets wrong, sector by sector
        fix = []
        for k in range(track.count):
            if built[k * SECTOR:(k + 1) * SECTOR] != track.sector(k):
                fix.append(k)
        assert len(fix) < 64, f"{len(fix)} sectors don't rebuild; the framing is wrong"
        os.makedirs(os.path.join(ASSETS, "fixups"), exist_ok=True)
        for k in fix:
            name = f"fixups/{k:06d}.bin"
            with open(os.path.join(ASSETS, name), "wb") as f:
                f.write(track.sector(k))
            layout["fixups"].append({"lba": k, "file": name})
        write_layout(layout)
        assert build(layout) == track.data
    with open(os.path.join(ASSETS, "cue"), "wb") as f:
        f.write(read_cue(v))
    print(f"{v}: {len(files)} files, {len(dirs)} directories, {track.count} sectors, "
          f"{len(layout['fixups'])} fixups; rebuilds")


def write_layout(layout):
    os.makedirs(ASSETS, exist_ok=True)
    with open(os.path.join(ASSETS, "layout.yaml"), "w") as f:
        f.write("# The data track (tools/disc.py; docs/LAYOUT.md, \"The disc\").  Generated.\n")
        yaml.safe_dump(layout, f, sort_keys=False, width=200)


def load_layout():
    with open(os.path.join(ASSETS, "layout.yaml")) as f:
        return yaml.safe_load(f)


def build(layout, python=False, override=None):
    override = override or {}
    n = layout["sectors"]
    buf = bytearray(n * SECTOR)
    forms = bytearray(n)
    # A Form 2 sector's EDC is optional: the stored one is recomputed, and
    # one stored as zero (the movies' audio sectors, the system area's last
    # four) stays zero.
    edc2 = bytearray(b"\1" * n)
    nxt = 0
    for e in layout["entries"]:
        lba, cnt = e["lba"], e["sectors"]
        assert lba >= nxt, f"entry at {lba} overlaps the one before"
        # gaps between entries (there are none on these discs) stay empty Form 1
        for k in range(nxt, lba):
            forms[k] = 1
        nxt = lba + cnt
        path = os.path.join(ASSETS, e.get("meta") or os.path.join("files", e["file"]))
        path = override.get(e.get("file"), path)
        with open(path, "rb") as f:
            data = f.read()
        if "meta" in e or e.get("raw"):
            assert len(data) == cnt * 2336, f"{path}: {len(data)} bytes, not {cnt} raw sectors"
            for i in range(cnt):
                o = (lba + i) * SECTOR
                buf[o + 16:o + SECTOR] = data[i * 2336:(i + 1) * 2336]
                forms[lba + i] = 2 if is_form2(buf[o + 16:o + 24]) else 1
                if forms[lba + i] == 2 and not any(buf[o + 2348:o + SECTOR]):
                    edc2[lba + i] = 0
        else:
            assert (len(data) + 2047) // 2048 == cnt, \
                f"{path}: {len(data)} bytes don't fit its {cnt} sectors (files can't move yet)"
            assert len(data) == e["size"] or "tail" not in e, f"{path}: changed size, and the original has a tail"
            tail = bytes.fromhex(e.get("tail", ""))
            data = data + tail
            for i in range(cnt):
                o = (lba + i) * SECTOR
                buf[o + 16:o + 24] = LAST if i == cnt - 1 else PLAIN
                chunk = data[i * 2048:(i + 1) * 2048]
                buf[o + 24:o + 24 + len(chunk)] = chunk
                forms[lba + i] = 1
    for k in range(nxt, n):
        forms[k] = 1
    cdsector.frame(buf, 0, forms, edc2, python=python)
    for fx in layout["fixups"]:
        with open(os.path.join(ASSETS, fx["file"]), "rb") as f:
            buf[fx["lba"] * SECTOR:(fx["lba"] + 1) * SECTOR] = f.read()
    return bytes(buf)


def cmd_build(v, out, overrides):
    layout = load_layout()
    assert layout["version"] == v, f"assets/disc/ holds {layout['version']}, not {v}"
    override = dict(o.split("=", 1) for o in overrides)
    known = {e["file"] for e in layout["entries"] if "file" in e}
    for k in override:
        assert k in known, f"{k} is no file of the disc"
    data = build(layout, override=override)
    with open(out, "wb") as f:
        f.write(data)
    ok = sha1(data) == layout["track1_sha1"]
    print(f"{out}: {'matches' if ok else 'differs from'} the original data track")


def cmd_image(v, outdir, check=True):
    import re
    cue = read_cue(v).decode("ascii")
    with open(os.path.join(ROOT, f"sr.{v}.sha1")) as f:
        sums = {name: h for h, name in (line.rstrip("\n").split("  ", 1) for line in f if line.strip())}
    bad = 0
    for n in range(1, 100):
        orig = f"{VERSIONS[v]} (Track {n}).bin"
        if f'"{orig}"' not in cue:
            break
        ours = f"sr.{v}.{n:02d}.bin"
        cue = cue.replace(f'"{orig}"', f'"{ours}"')
        out = os.path.join(outdir, ours)
        if n > 1:
            if os.path.exists(out):
                os.remove(out)
            try:
                os.link(track_path(v, n), out)
            except OSError:
                shutil.copyfile(track_path(v, n), out)
        with open(out, "rb") as f:
            h = sha1(f.read())
        if check and h != sums[orig]:
            print(f"{out}: differs from {orig}")
            bad += 1
    with open(os.path.join(outdir, f"sr.{v}.cue"), "w", newline="") as f:
        f.write(cue)
    if bad:
        sys.exit(1)
    print(f"{outdir}/sr.{v}.cue: " + ("every track matches the original disc" if check else "written"))


def cmd_ls(v):
    with open(track_path(v, 1), "rb") as f:
        track = Track(f.read())
    files, dirs = walk_iso(track)
    for path, lba, size in sorted(files + [(d + "/", l, s) for d, l, s in dirs], key=lambda x: x[1]):
        sub = track.subheader(lba)
        print(f"{lba:7d} {size:10d} {'F2' if is_form2(sub) else 'F1'} {sub[:4].hex()} {path}")


def selftest():
    """The C framing and the Python one agree on random sectors of both forms."""
    import random
    rnd = random.Random(1)
    n = 8
    buf = bytearray(n * SECTOR)
    forms, edc2 = bytearray(), bytearray()
    for i in range(n):
        o = i * SECTOR
        form = 1 + (i & 1)
        sub = bytes((rnd.randrange(4), rnd.randrange(32), 0x20 if form == 2 else 0x08, 0))
        buf[o + 16:o + 24] = sub * 2
        buf[o + 24:o + SECTOR] = bytes(rnd.randrange(256) for _ in range(SECTOR - 24))
        forms.append(form)
        edc2.append(i != 3)
    a = bytearray(buf)
    cdsector.frame(a, 12345, forms, edc2, python=True)
    # a known value: the EDC of an all-zero Form 1 user area is 0
    assert cdsector.edc(bytes(2056)) == 0
    if cdsector.have_c():
        b = bytearray(buf)
        cdsector.frame(b, 12345, forms, edc2)
        assert a == b, "the C and Python framing differ"
        print("selftest: C and Python framing agree")
    else:
        print("selftest: Python framing ran (the C library isn't built)")


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    cmd = sys.argv[1]
    if cmd == "selftest":
        return selftest()
    v = sys.argv[2]
    if v not in VERSIONS:
        sys.exit(f"unknown version {v}; expected one of {' '.join(VERSIONS)}")
    if cmd == "extract":
        if os.path.isdir(ASSETS):
            shutil.rmtree(ASSETS)
        extract(v)
    elif cmd == "build":
        cmd_build(v, sys.argv[3], sys.argv[4:])
    elif cmd == "image":
        cmd_image(v, sys.argv[3], "--no-check" not in sys.argv[4:])
    elif cmd == "ls":
        cmd_ls(v)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()

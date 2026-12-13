#!/usr/bin/env python3
"""Make a FutureTankSR resource pack from a texture dump.

    futuretanksr --renderer gl --dump-textures DUMP DISC.cue      (play; the dump is written at exit)
    port/tools/make_pack.py DUMP mypack.zip                       a pack: each texture 4x, Scale4x
    port/tools/make_pack.py DUMP mypack --scale 2 --filter nearest   the unzipped tree
    port/tools/make_pack.py DUMP-US DUMP-EU both.zip                 several dumps (us's and eu's) in one pack
    futuretanksr --pack mypack.zip DISC.cue

The dump holds the textures the game was seen to use, as the GL renderer
names them (docs/PORT.md, "Resource packs"): t4-<texels>-<clut>.png (a 4-bit
texture through one CLUT), t4-<texels>.png (the same texels under any CLUT,
each texel as the CLUT with the most contrast it was drawn under drew it:
the least fog, the most light), t8-..., t15-<texels>.png (15-bit textures,
and the pictures the game uploads straight into the display).  Each is the
original's size; texels the game never sampled are transparent.

This script upscales each texture (--scale K: 4; --filter scale2x, the EPX /
AdvMAME2x rule applied log2 K times, or nearest) and writes the pack:
pack.yaml and textures/NAME.png, with each any-CLUT texture's reference
image beside it (textures/NAME.ref.png: the dump's picture as it is, what
the replacement is painted against).  One replacement then serves a texture
under every CLUT: the port draws it relative to the colours the game's CLUT
gives each texel (the land's fog and lighting, animated CLUTs, a texture
page's CLUTs for its other pictures), so the per-CLUT dumps of such a
texture are left out (--per-clut keeps them: a replacement for one CLUT is
drawn as it is, before the any-CLUT one).  --any-clut-plain leaves the
reference images out (the any-CLUT replacements then drawn the same under
every CLUT, as before they existed).  Repaint the PNGs (any whole multiple
of the original's size, RGBA, alpha 0 transparent; keep NAME.ref.png as it
is) and drop the ones you don't change.  Several dumps make one pack of
them all (a name in more than one is taken from the first): the names are
the textures' content, so a pack of us's and eu's dumps serves both
versions (docs/PORT.md, "Resource packs": most of their textures have the
same names).  --only PREFIX
keeps the names starting so; --tint R,G,B,A mixes every opaque pixel A/255
of the way to that colour (a test pack whose changes can be seen).

Everything in a dump comes from your disc: don't share it, or packs made
of it unchanged.  It needs pypng (the venv `make setup` makes: .env), and
runs itself again under .env's Python if it is missing.
"""
import argparse
import os
import sys
import zipfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
VENV_PY = ROOT / ".env" / "bin" / "python3"

try:
    import png
except ImportError:
    if VENV_PY.exists() and Path(sys.prefix).resolve() != (ROOT / ".env").resolve():
        os.execv(str(VENV_PY), [str(VENV_PY), __file__] + sys.argv[1:])
    sys.exit("make_pack.py needs pypng (pip install pypng, or make setup's .env)")


def read_rgba(path):
    w, h, rows, info = png.Reader(filename=str(path)).asRGBA8()
    px = []
    for row in rows:
        row = bytes(row)
        px.extend(int.from_bytes(row[i:i + 4], "big") for i in range(0, 4 * w, 4))
    return w, h, px


def write_rgba(path_or_file, w, h, px):
    rows = []
    for y in range(h):
        rows.append(b"".join(p.to_bytes(4, "big") for p in px[y * w:(y + 1) * w]))
    writer = png.Writer(w, h, greyscale=False, alpha=True, compression=9)
    if hasattr(path_or_file, "write"):
        writer.write(path_or_file, rows)
    else:
        with open(path_or_file, "wb") as f:
            writer.write(f, rows)


def scale2x(w, h, px):
    """EPX / AdvMAME2x: each pixel 2x2, its corners taken from the
    neighbours along an edge."""
    out = [0] * (4 * w * h)
    ow = 2 * w
    for y in range(h):
        row = px[y * w:(y + 1) * w]
        up = px[(y - 1) * w:y * w] if y else row
        dn = px[(y + 1) * w:(y + 2) * w] if y + 1 < h else row
        o0 = 2 * y * ow
        o1 = o0 + ow
        for x in range(w):
            p = row[x]
            a = up[x]
            d = dn[x]
            c = row[x - 1] if x else p
            b = row[x + 1] if x + 1 < w else p
            e0 = e1 = e2 = e3 = p
            if c == a and c != d and a != b:
                e0 = a
            if a == b and a != c and b != d:
                e1 = b
            if d == c and d != b and c != a:
                e2 = c
            if b == d and b != a and d != c:
                e3 = d
            out[o0 + 2 * x] = e0
            out[o0 + 2 * x + 1] = e1
            out[o1 + 2 * x] = e2
            out[o1 + 2 * x + 1] = e3
    return 2 * w, 2 * h, out


def nearest(w, h, px, k):
    out = []
    for y in range(h):
        row = []
        for p in px[y * w:(y + 1) * w]:
            row.extend([p] * k)
        out.extend(row * k)
    return w * k, h * k, out


def tint(px, rgba):
    r, g, b, a = rgba
    out = []
    for p in px:
        if p & 0xFF:
            pr, pg, pb = p >> 24, (p >> 16) & 0xFF, (p >> 8) & 0xFF
            pr += (r - pr) * a // 255
            pg += (g - pg) * a // 255
            pb += (b - pb) * a // 255
            p = (pr << 24) | (pg << 16) | (pb << 8) | (p & 0xFF)
        out.append(p)
    return out


def convert(job):
    src, dst, scale, filt, tint_rgba = job
    w, h, px = read_rgba(src)
    if tint_rgba:
        px = tint(px, tint_rgba)
    k = scale
    if filt == "scale2x":
        while k > 1 and k % 2 == 0:
            w, h, px = scale2x(w, h, px)
            k //= 2
    if k > 1:
        w, h, px = nearest(w, h, px, k)
    write_rgba(dst, w, h, px)
    return dst


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("paths", type=Path, nargs="+", metavar="DUMP... OUT",
                    help="--dump-textures directories, then the pack: a .zip, else a directory")
    ap.add_argument("--scale", type=int, default=4, help="pixels a texel (4)")
    ap.add_argument("--filter", choices=("scale2x", "nearest"), default="scale2x")
    ap.add_argument("--only", action="append", default=[], help="only names starting so (again for more)")
    ap.add_argument("--tint", help="R,G,B,A: every opaque pixel A/255 of the way to R,G,B")
    ap.add_argument("--name", default=None, help="the pack's name (pack.yaml)")
    ap.add_argument("--per-clut", action="store_true",
                    help="keep the per-CLUT textures of the any-CLUT ones too")
    ap.add_argument("--any-clut-plain", action="store_true",
                    help="leave the reference images out (any-CLUT replacements drawn the same under every CLUT)")
    ap.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 1)
    args = ap.parse_args()

    if args.scale < 1:
        sys.exit("--scale: 1 or more")
    tint_rgba = tuple(int(v) for v in args.tint.split(",")) if args.tint else None
    if tint_rgba and len(tint_rgba) != 4:
        sys.exit("--tint R,G,B,A")
    if len(args.paths) < 2:
        ap.error("a dump and the pack")
    args.out, dumps = args.paths[-1], args.paths[:-1]
    found = {}
    for dump in dumps:
        for p in dump.glob("t*.png"):
            if not p.name.endswith(".ref.png") and (not args.only or any(p.name.startswith(o) for o in args.only)):
                found.setdefault(p.name, p)
    names = sorted(found.values(), key=lambda p: p.name)
    # the any-CLUT textures (t4-<texels>, t8-<texels>): their reference images
    anyc = {p.stem for p in names if p.stem.count("-") == 1 and p.stem[:3] in ("t4-", "t8-")}
    if not args.per_clut:
        names = [p for p in names if p.stem.count("-") < 2 or p.stem.rsplit("-", 1)[0] not in anyc]
    refs = [] if args.any_clut_plain else [(found[f"{n}.png"], f"{n}.ref.png") for n in sorted(anyc)
                                            if f"{n}.png" in found]
    if not names:
        sys.exit(f"{' '.join(map(str, dumps))}: no textures (t*.png) there")
    as_zip = args.out.suffix.lower() == ".zip"
    tree = args.out.with_suffix(".tmp") if as_zip else args.out
    (tree / "textures").mkdir(parents=True, exist_ok=True)
    jobs = [(p, tree / "textures" / p.name, args.scale, args.filter, tint_rgba) for p in names]
    with ProcessPoolExecutor(max_workers=args.jobs) as ex:
        list(ex.map(convert, jobs))
    for src, dst in refs:
        (tree / "textures" / dst).write_bytes(src.read_bytes())
    files = [p.name for p in names] + [dst for _, dst in refs]
    name = args.name or f"{'+'.join(d.name for d in dumps)} x{args.scale} {args.filter}"
    (tree / "pack.yaml").write_text(
        "# A FutureTankSR resource pack (docs/PORT.md, \"Resource packs\"), made by\n"
        "# port/tools/make_pack.py from a texture dump: it holds the game's art, so it is\n"
        "# for your own use only.\n"
        "format: 1\n"
        f"name: \"{name}\"\n")
    if as_zip:
        with zipfile.ZipFile(args.out, "w", zipfile.ZIP_STORED) as z:
            z.write(tree / "pack.yaml", "pack.yaml")
            for f in files:
                z.write(tree / "textures" / f, "textures/" + f)
        for f in files:
            (tree / "textures" / f).unlink()
        (tree / "textures").rmdir()
        (tree / "pack.yaml").unlink()
        tree.rmdir()
    print(f"{args.out}: {len(names)} textures ({len(refs)} any-CLUT with a reference image), "
          f"x{args.scale} ({args.filter})")


if __name__ == "__main__":
    main()

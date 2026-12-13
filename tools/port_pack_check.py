#!/usr/bin/env python3
"""Are resource packs applied, and do they change only pictures?
(docs/PORT.md, "Resource packs".)

    tools/port_pack_check.py EXE CUE INPUT FRAMES DIR [--state-exe EXE]

Runs the port headless with the GL renderer at scale 2 and the input
script for FRAMES frames, three times at once:

  plain   nothing else;
  dump    --dump-textures DIR/dump (every texture the game uses, as PNGs);
  pack    --pack DIR/tint.zip, a pack port/tools/make_pack.py makes of that
          dump: every texture twice as wide and high, each opaque pixel
          5/8 of the way to magenta, one replacement for each texture under
          every CLUT (its reference image beside it), but for the 15-bit ones.

and, at scale 1, with the same pack: `soft-pack` the software renderer,
`gl1-pack` GL at scale 1 (each texel its replacement's pixels averaged),
against `soft` (the software renderer without it, which GL at scale 1
draws too).

It checks: the dump run's pictures (each frame's hash) are the plain
run's, and so is the sound of all three (--wav); the pack's replacements
were drawn (its log's counts) and changed at least a quarter of the
frames; every pixel of the shots (every 300 frames) that the pack changed
moved toward magenta (green down, red and blue up, each within 2 for
the filtering), from the plain run's pixel or one within a native pixel
of it (where the replacement's texel edges fall a little apart from the
GPU's nearest texels'), so what changed is the pack's textures and
nothing else (but for one changed pixel in 10000 at most: a texel edge
further off, a replacement drawn under an animated CLUT).  At scale 1 the
same: drawn, a quarter of the frames changed, every changed pixel toward
magenta (from `soft`'s), and GL's frames the software renderer's.

That the CLUTs' shades are kept (the land's fog and lighting, animated
CLUTs): three packs of the dump as it is (the identity, twice as wide and
high), run at once with shots: `per` one replacement for each CLUT (drawn
as it is), `ref` one for each texture under any CLUT with its reference
image (drawn relative to the colours the polygon's CLUT gives its texels),
`plain` the same without the reference images (drawn the same under every
CLUT).  `ref` must be as
near to `per` as `plain` is far from it: its mean difference under a fifth
of `plain`'s.

With --state-exe (a PORT_STATE_SECTIONS build: docs/PORT.md,
"Widescreen"), the game's state is compared too: --state-log with and
without the pack (and with xBR as the 2D filter), without ASLR, must be
the same, line for line (GL at scale 4, 1 and the software renderer with
the pack).

Everything is generated from the disc in DIR (never committed: the dump
and the pack are the game's art).
"""
import argparse
import hashlib
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def read_bmp(path):
    d = path.read_bytes()
    off = struct.unpack_from("<I", d, 10)[0]
    w, h = struct.unpack_from("<ii", d, 18)
    bp = struct.unpack_from("<H", d, 28)[0] // 8
    stride = (w * bp + 3) & ~3
    px = []
    for y in range(abs(h)):
        sy = abs(h) - 1 - y if h > 0 else y
        r = d[off + sy * stride:off + sy * stride + w * bp]
        px.append((r[2::bp], r[1::bp], r[0::bp]))
    return w, abs(h), px


def toward(r0, g0, b0, r1, g1, b1):
    """r1, g1, b1 is r0, g0, b0 moved toward magenta (or kept), within 2"""
    return g1 <= g0 + 2 and r1 + 2 >= r0 and b1 + 2 >= b0


def run(cmd, out, err, env):
    with open(out, "w") as o, open(err, "w") as e:
        return subprocess.Popen(cmd, stdout=o, stderr=e, env=env)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("exe")
    ap.add_argument("cue")
    ap.add_argument("input")
    ap.add_argument("frames", type=int)
    ap.add_argument("dir", type=Path)
    ap.add_argument("--state-exe")
    a = ap.parse_args()

    d = a.dir
    d.mkdir(parents=True, exist_ok=True)
    for sub in ("dump", "shots-plain", "shots-pack", "shots-id-per", "shots-id-ref", "shots-id-plain", "shots-soft",
                "shots-soft-pack", "shots-gl1-pack"):
        (d / sub).mkdir(exist_ok=True)
        for f in (d / sub).iterdir():
            f.unlink()
    env = dict(os.environ, AMD_DEBUG="nodcc,nooptvariant", RADV_DEBUG="nodcc")
    base = ["nice", "-n", "10", a.exe, "--headless", "--renderer", "gl", "--scale", "2", "--no-interpolate",
            "--no-sound", "--frames", str(a.frames), "--hash", "--input", a.input]
    shots = ["--shot-every", "300"]

    # 1. the plain and the dump runs
    procs = [run(base + ["--wav", str(d / "plain.wav"), "--shots", str(d / "shots-plain")] + shots + [a.cue],
                 d / "plain.hash", d / "plain.log", env),
             run(base + ["--wav", str(d / "dump.wav"), "--dump-textures", str(d / "dump"), a.cue],
                 d / "dump.hash", d / "dump.log", env)]
    if any(p.wait() for p in procs):
        sys.exit("port-pack-check: a run failed (plain.log, dump.log)")
    ndump = len(list((d / "dump").glob("t*.png")))
    if ndump == 0:
        sys.exit("port-pack-check: no textures dumped (has the port its GL renderer here?)")

    # 2. the pack
    mk = [sys.executable, str(ROOT / "port/tools/make_pack.py"), str(d / "dump")]
    common = ["--scale", "2", "--filter", "nearest", "--name", "port-pack-check"]
    for out, extra in (("tint", ["--tint", "255,0,255,160"]), ("id-ref", []), ("id-plain", ["--any-clut-plain"]),
                       ("id-per", ["--per-clut", "--any-clut-plain"])):
        subprocess.run(mk + [str(d / f"{out}.zip")] + common + extra, check=True, stdout=subprocess.DEVNULL)

    # 3. with it, and the identity packs
    procs = [run(base + ["--wav", str(d / "pack.wav"), "--pack", str(d / "tint.zip"), "--shots",
                         str(d / "shots-pack")] + shots + [a.cue], d / "pack.hash", d / "pack.log", env)]
    for n in ("id-per", "id-ref", "id-plain"):
        procs.append(run(base + ["--pack", str(d / f"{n}.zip"), "--shots", str(d / f"shots-{n}")] + shots + [a.cue],
                         d / f"{n}.hash", d / f"{n}.log", env))
    # (scale 1: the software renderer without and with it, GL with it)
    one = ["nice", "-n", "10", a.exe, "--headless", "--no-interpolate", "--no-sound", "--frames", str(a.frames),
           "--hash", "--input", a.input]
    for n, extra in (("soft", ["--renderer", "soft"]),
                     ("soft-pack", ["--renderer", "soft", "--pack", str(d / "tint.zip")]),
                     ("gl1-pack", ["--renderer", "gl", "--scale", "1", "--pack", str(d / "tint.zip")])):
        procs.append(run(one + extra + ["--shots", str(d / f"shots-{n}")] + shots + [a.cue], d / f"{n}.hash",
                         d / f"{n}.log", env))
    if any(p.wait() for p in procs):
        sys.exit("port-pack-check: a pack's run failed (pack.log, id-*.log, soft*.log, gl1-pack.log)")

    fails = []
    plain = (d / "plain.hash").read_text().split("\n")
    if (d / "dump.hash").read_text().split("\n") != plain:
        fails.append("--dump-textures changed the pictures")
    sums = {n: hashlib.sha1((d / f"{n}.wav").read_bytes()).hexdigest() for n in ("plain", "dump", "pack")}
    if len(set(sums.values())) != 1:
        fails.append(f"the sound differs: {sums}")
    log = (d / "pack.log").read_text()
    m = re.search(r"pack: (\d+) replacements loaded, (\d+) triangles and (\d+) uploads", log)
    if not m or int(m.group(2)) == 0:
        fails.append("the pack's replacements weren't drawn (pack.log)")
    packed = (d / "pack.hash").read_text().split("\n")
    changed = sum(1 for x, y in zip(plain, packed) if x != y)
    if changed * 4 < a.frames:
        fails.append(f"only {changed} of {a.frames} frames changed")

    # 4. what changed in the shots moved toward magenta
    def toward_shots(base_dir, pack_dir):
        nshots = npix = bad = 0
        for s in sorted((d / base_dir).glob("*.bmp")):
            t = d / pack_dir / s.name
            if not t.exists():
                fails.append(f"no {t}")
                continue
            w, h, pa = read_bmp(s)
            w2, h2, pb = read_bmp(t)
            if (w, h) != (w2, h2):
                fails.append(f"{s.name}: the shots' sizes differ")
                continue
            nshots += 1
            for y, ((ra, ga, ba), (rb, gb, bb)) in enumerate(zip(pa, pb)):
                if ra == rb and ga == gb and ba == bb:
                    continue
                for x in range(w):
                    if ra[x] == rb[x] and ga[x] == gb[x] and ba[x] == bb[x]:
                        continue
                    npix += 1
                    if toward(ra[x], ga[x], ba[x], rb[x], gb[x], bb[x]):
                        continue
                    # (or toward a pixel a native pixel away: a texel's edge
                    # where the replacement is sampled a little apart from the
                    # GPU's nearest texel, an edge cut from its alpha)
                    if not any(toward(pa[yy][0][xx], pa[yy][1][xx], pa[yy][2][xx], rb[x], gb[x], bb[x])
                               for yy in range(max(0, y - 2), min(h, y + 3))
                               for xx in range(max(0, x - 2), min(w, x + 3))):
                        bad += 1
        return nshots, npix, bad
    nshots, npix, bad = toward_shots("shots-plain", "shots-pack")
    if npix == 0:
        fails.append("no shot changed")
    if bad * 10000 > npix:
        fails.append(f"{bad} of {npix} changed pixels didn't move toward magenta")

    # 4a. at scale 1: the software renderer's and GL's
    soft = (d / "soft.hash").read_text().split("\n")
    one = {}
    for n, what in (("soft-pack", "polygons"), ("gl1-pack", "triangles")):
        lg = (d / f"{n}.log").read_text()
        m1 = re.search(r"pack: (\d+) replacements loaded, (\d+) " + what, lg)
        if not m1 or int(m1.group(2)) == 0:
            fails.append(f"{n}: the pack's replacements weren't drawn ({n}.log)")
        ch = sum(1 for x, y in zip(soft, (d / f"{n}.hash").read_text().split("\n")) if x != y)
        if ch * 4 < a.frames:
            fails.append(f"{n}: only {ch} of {a.frames} frames changed")
        ns, npx, bd = toward_shots("shots-soft", f"shots-{n}")
        if npx == 0 or bd * 10000 > npx:
            fails.append(f"{n}: {bd} of {npx} changed pixels didn't move toward magenta")
        one[n] = (ch, npx, bd)
    same1 = sum(1 for x, y in zip((d / "soft-pack.hash").read_text().splitlines(),
                                  (d / "gl1-pack.hash").read_text().splitlines()) if x == y)
    if same1 < a.frames:
        fails.append(f"at scale 1 GL's frames with the pack aren't the software renderer's ({same1} of {a.frames})")

    # 4b. the CLUTs' shades: the identity packs against the per-CLUT one
    def mean_diff(x, y):
        tot = n = 0
        for s in sorted((d / f"shots-{x}").glob("*.bmp")):
            w, h, pa = read_bmp(s)
            _, _, pb = read_bmp(d / f"shots-{y}" / s.name)
            n += w * h
            for ca, cb in zip(pa, pb):
                if ca == cb:
                    continue
                for c in range(3):
                    tot += sum(abs(p - q) for p, q in zip(ca[c], cb[c]))
        return tot / n if n else 0.0
    d_ref, d_plain = mean_diff("id-per", "id-ref"), mean_diff("id-per", "id-plain")
    if d_plain == 0 or d_ref * 5 > d_plain:
        fails.append(f"the reference images don't keep the shades: the any-CLUT identity pack is {d_ref:.2f} "
                     f"off the per-CLUT one (mean |r|+|g|+|b|), {d_plain:.2f} without them")

    # 5. the game's state
    state = ""
    if a.state_exe:
        sb = ["setarch", "-R", "nice", "-n", "10", a.state_exe, "--headless", "-q", "--no-sound", "--frames",
              str(a.frames), "--input", a.input]
        runs = {"soft": [], "gl": ["--renderer", "gl", "--scale", "4"],
                "gl-pack": ["--renderer", "gl", "--scale", "4", "--pack", str(d / "tint.zip")],
                "gl-pack-xbr": ["--renderer", "gl", "--scale", "4", "--2d-filter", "xbr", "--pack",
                                str(d / "tint.zip")],
                "gl1-pack": ["--renderer", "gl", "--scale", "1", "--pack", str(d / "tint.zip")],
                "soft-pack": ["--pack", str(d / "tint.zip")]}
        procs = {n: subprocess.Popen(sb + f + ["--state-log", str(d / f"state.{n}.txt"), a.cue], env=env)
                 for n, f in runs.items()}
        if any(p.wait() for p in procs.values()):
            fails.append("a --state-log run failed")
        else:
            logs = {n: (d / f"state.{n}.txt").read_bytes() for n in runs}
            if len(set(logs.values())) != 1:
                fails.append("the game's state differs: " + ", ".join(
                    f"{n} {hashlib.sha1(v).hexdigest()[:12]}" for n, v in logs.items()))
            state = f"; the game's state the same with and without it ({len(logs)} --state-log runs)"

    r = (m.group(1), m.group(2), m.group(3)) if m else (0, 0, 0)
    print(f"port-pack-check: {ndump} textures dumped; the pack's {r[0]} replacements drew {r[1]} triangles "
          f"and {r[2]} uploads; {changed} of {a.frames} frames changed, {npix} pixels in {nshots} shots, "
          f"{npix - bad} toward magenta; the CLUTs' shades kept (identity packs: under any CLUT {d_ref:.2f} off "
          f"one for each CLUT, {d_plain:.2f} without reference images); at scale 1 {one.get('soft-pack', (0,))[0]} "
          f"frames changed, {one.get('soft-pack', (0, 0))[1]} pixels toward magenta, GL's frames the software "
          f"renderer's ({same1} of {a.frames}); the sound and the dump run's pictures "
          f"{'unchanged' if not fails else 'checked'}{state}")
    if fails:
        for f in fails:
            print("port-pack-check: FAIL: " + f, file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()

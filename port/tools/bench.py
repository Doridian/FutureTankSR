#!/usr/bin/env python3
"""FutureTankSR's benchmark (docs/PORT.md, "Performance"): the port headless
over mission1's script with --bench, in a set of configurations, each run
some times and the best run kept (the least total CPU time a frame), and a
table of each one's CPU time a frame by part, the GPU's, and the draw calls.

    port/tools/bench.py [--exe build/port/futuretanksr] [--runs 3]
        [--frames 7800] [--from 2200] [--only NAME,...] [--version us] [DISC.cue]

--from is the first frame counted (2200: the mission, after the menus and
the briefing).  With a GL configuration the GPU's time is a timer query's
(desktop GL).  radeonsi's options for the same pictures as the software
renderer (docs/PORT.md, "Determinism") are set unless AMD_DEBUG is.
"""
import argparse
import os
import re
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))

CONFIGS = [
    ("soft", ["--renderer", "soft"]),
    ("gl 1x", ["--renderer", "gl"]),
    ("gl 3x 16:9", ["--renderer", "gl", "--scale", "3", "--aspect", "16:9"]),
    # the page's every enhancement: 16:9, in-between images, HD text, draw distance 2
    ("gl 3x 16:9 all", ["--renderer", "gl", "--scale", "3", "--aspect", "16:9", "--fps", "120",
                        "--draw-distance", "2"]),
    # the heaviest: 4x with 4 samples, 21:9, the farthest, 144 images a second
    ("gl 4x heavy", ["--renderer", "gl", "--scale", "4", "--msaa", "4", "--aspect", "21:9",
                     "--draw-distance", "max", "--fps", "144"]),
]


def run(exe, disc, inp, frames, start, args):
    cmd = [exe, "--headless", "-q", "--frames", str(frames), "--input", inp, "--bench-from", str(start)] + args + [disc]
    p = subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    if p.returncode != 0:
        sys.exit("bench: %s failed:\n%s" % (" ".join(cmd), p.stderr))
    parts, counts = {}, {}
    for line in p.stderr.splitlines():
        m = re.match(r"bench:\s+(.+?)\s{2,}([\d.]+)( a frame)?", line)
        if not m:
            continue
        (counts if m.group(3) else parts)[m.group(1)] = float(m.group(2))
        if m.group(1) == "total":
            t = re.search(r"median ([\d.]+), 95% ([\d.]+), 99% ([\d.]+), max ([\d.]+)", line)
            if t:
                parts["p95"] = float(t.group(2))
                parts["max"] = float(t.group(4))
    return parts, counts


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("disc", nargs="?")
    ap.add_argument("--exe", default=os.path.join(ROOT, "build", "port", "futuretanksr"))
    ap.add_argument("--version", default="us")
    ap.add_argument("--runs", type=int, default=3)
    ap.add_argument("--frames", type=int, default=7800)
    ap.add_argument("--from", dest="start", type=int, default=2200)
    ap.add_argument("--only", help="configurations by name, comma-separated")
    a = ap.parse_args()
    disc = a.disc or os.path.join(ROOT, "disc", a.version,
                                  "Steel Reign (USA).cue" if a.version == "us" else "Steel Reign (Europe).cue")
    inp = os.path.join(ROOT, "tools", "inputs", "mission1.%s.txt" % a.version)
    os.environ.setdefault("AMD_DEBUG", "nodcc,nooptvariant")
    configs = CONFIGS
    if a.only:
        want = a.only.split(",")
        configs = [c for c in CONFIGS if c[0] in want]
    rows = []
    for name, args in configs:
        best = None
        for _ in range(a.runs):
            r = run(a.exe, disc, inp, a.frames, a.start, args)
            if best is None or r[0].get("total", 1e9) < best[0].get("total", 1e9):
                best = r
        rows.append((name, best))
        print("%s: %.3f ms a frame" % (name, best[0].get("total", 0)), file=sys.stderr)
    keys = []
    for _, (parts, _c) in rows:
        for k in parts:
            if k not in keys and k not in ("total", "p95", "max", "GPU"):
                keys.append(k)
    cols = keys + ["total", "p95", "max", "GPU"]
    ckeys = ["draws", "batches", "prims", "in-betweens", "end: overlap", "end: state", "end: texture", "end: vram",
             "end: full"]
    print("| configuration | " + " | ".join(cols + ckeys) + " |")
    print("| --- " * (1 + len(cols) + len(ckeys)) + "|")
    for name, (parts, counts) in rows:
        cells = ["%.3f" % parts[k] if k in parts else "" for k in cols]
        cells += ["%.1f" % counts[k] if k in counts else "" for k in ckeys]
        print("| %s | %s |" % (name, " | ".join(cells)))


if __name__ == "__main__":
    main()

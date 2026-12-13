#!/usr/bin/env python3
"""Are mods read in place of the disc's files, and does nothing change
without them?  (docs/PORT.md, "Mods".)

    tools/port_mod_check.py EXE CUE INPUT FRAMES DIR

Makes trivial mods in DIR from the disc's own files (the extract's
assets/disc/files/: never committed, they are the game's) and runs the
port headless with the input script for FRAMES frames, five times at once,
each with --digest-log (each frame's picture hash and the game's
variables) and --wav:

  none    no mod;
  same    a zip with the disc's own STEEL/TIM/BG.TIM (a file read by
          name), STEEL/XA/LEVELS.XA and STEEL/MOVIES/STEEL.STR (real-time
          sectors: raw 2336-byte sectors, as the extract keeps them): every
          picture, the variables and the sound must be none's, so the mod's
          sectors are read where the disc's were, byte for byte;
  tim     a directory with BG.TIM's picture inverted (the title picture):
          some pictures must change, and only pictures (the variables and
          the sound are none's);
  order   that mod, then `same` after it (the later one's file wins):
          none's again;
  big     BG.TIM inverted and 5000 bytes longer (a file larger than the
          disc's goes past the disc's end): the log must say so, and the
          run must reach its end.

That nothing changes without a mod is make port-ref-check's (every frame
of mission1 against the reference).
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FILES = ROOT / "assets" / "disc" / "files"
TIM = "STEEL/TIM/BG.TIM"
RAW = ["STEEL/XA/LEVELS.XA", "STEEL/MOVIES/STEEL.STR"]
YAML = "format: 1\nname: {}\n"


def mod_dir(path, name, files):
    if path.exists():
        shutil.rmtree(path)
    path.mkdir(parents=True)
    (path / "mod.yaml").write_text(YAML.format(name))
    for disc_path, data in files.items():
        p = path / disc_path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)


def inverted(tim):
    # a TIM: its header, CLUT block and pixels; every byte after the
    # header's 8 and the block headers flipped in its low 5 bits is enough
    # to change the picture (colours or indices)
    d = bytearray(tim)
    for i in range(40, len(d)):
        d[i] ^= 0x1F
    return bytes(d)


def frames(path):
    out = []
    for line in open(path):
        f = line.split()
        if len(f) >= 3 and f[0].isdigit():
            out.append((f[1], " ".join(f[2:])))
    return out


def main():
    p = argparse.ArgumentParser()
    p.add_argument("exe")
    p.add_argument("cue")
    p.add_argument("input")
    p.add_argument("frames", type=int)
    p.add_argument("dir")
    args = p.parse_args()
    work = Path(args.dir).resolve()
    work.mkdir(parents=True, exist_ok=True)
    if not (FILES / TIM).exists():
        sys.exit(f"port_mod_check: no {FILES / TIM}: make extract first")

    tim = (FILES / TIM).read_bytes()
    same = work / "same.zip"
    with zipfile.ZipFile(same, "w", zipfile.ZIP_STORED) as z:
        z.writestr("same/mod.yaml", YAML.format("the disc's own"))
        z.writestr("same/" + TIM, tim)
        for r in RAW:
            z.write(FILES / r, "same/" + r)
    mod_dir(work / "tim", "BG.TIM inverted", {TIM: inverted(tim)})
    mod_dir(work / "big", "BG.TIM inverted and longer", {TIM: inverted(tim) + bytes(5000)})

    runs = {
        "none": [],
        "same": ["--mod", str(same)],
        "tim": ["--mod", str(work / "tim")],
        "order": ["--mod", str(work / "tim"), "--mod", str(same)],
        "big": ["--mod", str(work / "big")],
    }
    procs = {}
    for name, extra in runs.items():
        cmd = ["nice", "-n", "10", str(Path(args.exe).resolve()), "--headless", "--frames", str(args.frames),
               "--input", str(Path(args.input).resolve()), "--digest-log", str(work / f"{name}.digest"),
               "--wav", str(work / f"{name}.wav")] + extra + [str(Path(args.cue).resolve())]
        procs[name] = subprocess.Popen(cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    logs = {}
    for name, proc in procs.items():
        logs[name] = proc.communicate()[0]
        (work / f"{name}.log").write_text(logs[name])
        if proc.returncode != 0 or "stopped at frame" not in logs[name]:
            sys.exit(f"port_mod_check: the {name} run failed:\n{logs[name][-2000:]}")

    def wav(name):
        return hashlib.sha1((work / f"{name}.wav").read_bytes()).hexdigest()

    ref = frames(work / "none.digest")
    fails = []
    for name in ("same", "order"):
        got = frames(work / f"{name}.digest")
        bad = next((i for i, (a, b) in enumerate(zip(ref, got)) if a != b), None)
        if bad is not None or len(got) != len(ref):
            fails.append(f"{name}: frame {bad} differs from none's")
        if wav(name) != wav("none"):
            fails.append(f"{name}: the sound differs")
        for r in ([TIM] + RAW if name == "same" else [TIM]):
            if f"mod: {r} from" not in logs[name]:
                fails.append(f"{name}: {r} not read from the mod")
    got = frames(work / "tim.digest")
    pics = sum(1 for a, b in zip(ref, got) if a[0] != b[0])
    state = sum(1 for a, b in zip(ref, got) if a[1] != b[1])
    if pics == 0:
        fails.append("tim: no picture changed")
    if state or wav("tim") != wav("none"):
        fails.append(f"tim: more than pictures changed ({state} frames' variables, the sound "
                     f"{'differs' if wav('tim') != wav('none') else 'the same'})")
    if "past the disc's end" not in logs["big"]:
        fails.append("big: not past the disc's end")
    if fails:
        sys.exit("port_mod_check: FAILED: " + "; ".join(fails))
    print(f"port_mod_check: {args.frames} frames; the disc's own BG.TIM, LEVELS.XA and STEEL.STR as a mod: every "
          f"picture, the variables and the sound the same; BG.TIM inverted: {pics} pictures changed, nothing "
          f"else; a later mod's file taken; a larger file read past the disc's end")


if __name__ == "__main__":
    main()
